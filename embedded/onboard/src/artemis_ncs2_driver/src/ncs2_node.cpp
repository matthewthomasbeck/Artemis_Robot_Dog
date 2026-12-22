#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstring>
#include <mutex>
#include <stdexcept>
#include <string>
#include <thread>
#include <utility>
#include <vector>

#include <openvino/openvino.hpp>
#include <rclcpp/rclcpp.hpp>
#include <std_msgs/msg/float32_multi_array.hpp>
#include <std_msgs/msg/multi_array_dimension.hpp>
#include <std_msgs/msg/string.hpp>

#include "artemis_ncs2_driver/tensor.hpp"

namespace artemis_ncs2_driver
{

namespace
{

using std_msgs::msg::Float32MultiArray;
using std_msgs::msg::MultiArrayDimension;
using std_msgs::msg::String;

constexpr auto kReopenEvery = std::chrono::seconds(1);

std::vector<std::size_t> staticShape(const ov::Output<const ov::Node> & port)
{
  const auto partial = port.get_partial_shape();
  if (partial.is_dynamic()) {
    throw std::runtime_error("NCS2 models need a fixed shape");
  }
  std::vector<std::size_t> shape;
  for (const auto & dim : port.get_shape()) {
    shape.push_back(dim);
  }
  return shape;
}

std::string typeText(const ov::element::Type & type)
{
  return type.get_type_name();
}

std::string portName(const ov::Output<const ov::Node> & port, const char * kind, std::size_t index)
{
  try {
    const std::string name = port.get_any_name();
    if (!name.empty()) {
      return name;
    }
  } catch (const std::exception &) {
  }
  return std::string(kind) + std::to_string(index);
}

std::string uniqueTopic(
  const std::string & prefix, const std::string & name, std::size_t index,
  const std::vector<std::string> & taken)
{
  std::string topic = prefix + "/" + topicToken(name);
  for (const auto & existing : taken) {
    if (existing == topic) {
      return topic + "_" + std::to_string(index);
    }
  }
  return topic;
}

void floatsToTensor(const std::vector<float> & values, ov::Tensor & tensor)
{
  const auto type = tensor.get_element_type();
  const std::size_t count = tensor.get_size();
  if (values.size() != count) {
    throw std::runtime_error("input tensor size changed after the model compiled");
  }
  if (type == ov::element::f32) {
    std::memcpy(tensor.data<float>(), values.data(), count * sizeof(float));
    return;
  }
  if (type == ov::element::f16) {
    f32ToF16(values.data(), reinterpret_cast<std::uint16_t *>(tensor.data()), count);
    return;
  }
  if (type == ov::element::i32) {
    auto * out = tensor.data<std::int32_t>();
    for (std::size_t i = 0; i < count; ++i) {
      out[i] = static_cast<std::int32_t>(values[i]);
    }
    return;
  }
  if (type == ov::element::u8) {
    auto * out = tensor.data<std::uint8_t>();
    for (std::size_t i = 0; i < count; ++i) {
      out[i] = static_cast<std::uint8_t>(values[i]);
    }
    return;
  }
  throw std::runtime_error("unsupported input element type " + typeText(type));
}

void tensorToFloats(const ov::Tensor & tensor, std::vector<float> & values)
{
  const auto type = tensor.get_element_type();
  const std::size_t count = tensor.get_size();
  values.resize(count);
  if (type == ov::element::f32) {
    std::memcpy(values.data(), tensor.data<float>(), count * sizeof(float));
    return;
  }
  if (type == ov::element::f16) {
    f16ToF32(reinterpret_cast<const std::uint16_t *>(tensor.data()), values.data(), count);
    return;
  }
  if (type == ov::element::i32) {
    const auto * in = tensor.data<std::int32_t>();
    for (std::size_t i = 0; i < count; ++i) {
      values[i] = static_cast<float>(in[i]);
    }
    return;
  }
  if (type == ov::element::u8) {
    const auto * in = tensor.data<std::uint8_t>();
    for (std::size_t i = 0; i < count; ++i) {
      values[i] = static_cast<float>(in[i]);
    }
    return;
  }
  throw std::runtime_error("unsupported output element type " + typeText(type));
}

Float32MultiArray packFloats(const std::vector<float> & values, const std::vector<std::size_t> & shape)
{
  Float32MultiArray msg;
  std::size_t stride = elementCount(shape);
  for (std::size_t i = 0; i < shape.size(); ++i) {
    MultiArrayDimension dim;
    dim.label = "d" + std::to_string(i);
    dim.size = static_cast<uint32_t>(shape[i]);
    dim.stride = static_cast<uint32_t>(stride);
    msg.layout.dim.push_back(dim);
    if (shape[i] > 0) {
      stride /= shape[i];
    }
  }
  msg.data = values;
  return msg;
}

}  // namespace

// Loads one OpenVINO IR onto the NCS2. Ports, shapes, and dtypes come from
// that compiled model, so a new IR does not need a driver change. ROS tensors
// are float32. The node converts to and from the model's own element type.
class Ncs2Node : public rclcpp::Node
{
public:
  Ncs2Node()
  : Node("ncs2_driver")
  {
    model_path_ = declare_parameter("model_path", std::string("/ws/models/model.xml"));
    device_ = declare_parameter("device", std::string("MYRIAD"));
    input_prefix_ = declare_parameter("input_prefix", std::string("/artemis/ncs2/in"));
    output_prefix_ = declare_parameter("output_prefix", std::string("/artemis/ncs2/out"));
    input_alias_ = declare_parameter("input_alias", std::string("/artemis/ncs2/input"));
    output_alias_ = declare_parameter("output_alias", std::string("/artemis/ncs2/output"));
    io_topic_ = declare_parameter("io_topic", std::string("/artemis/ncs2/io"));
    const double stats_period = declare_parameter("stats_period", 5.0);

    if (model_path_.empty() || device_.empty()) {
      throw std::runtime_error("model_path and device must be set");
    }

    io_pub_ = create_publisher<String>(io_topic_, rclcpp::QoS(1).transient_local());
    if (stats_period > 0.0) {
      stats_timer_ = create_wall_timer(
        std::chrono::duration<double>(stats_period), [this] {logStats();});
    }
    last_stats_time_ = std::chrono::steady_clock::now();
    worker_ = std::thread([this] {run();});
  }

  ~Ncs2Node() override
  {
    running_ = false;
    if (worker_.joinable()) {
      worker_.join();
    }
  }

private:
  struct Port
  {
    std::string name;
    std::string topic;
    std::vector<std::size_t> shape;
    ov::element::Type type;
    std::vector<float> latest;
    bool have = false;
  };

  void run()
  {
    while (running_ && rclcpp::ok()) {
      if (!ready_) {
        std::string error;
        if (!load(error)) {
          RCLCPP_WARN_THROTTLE(
            get_logger(), *get_clock(), 10000, "%s (retrying every second)", error.c_str());
          waitToReopen();
          continue;
        }
      }
      std::this_thread::sleep_for(std::chrono::milliseconds(50));
    }
  }

  bool load(std::string & error)
  {
    try {
      const auto devices = core_.get_available_devices();
      bool found = false;
      for (const auto & name : devices) {
        if (name == device_ || name.find(device_) == 0) {
          found = true;
          break;
        }
      }
      if (!found) {
        error = device_ + " is not available";
        return false;
      }

      auto model = core_.read_model(model_path_);
      auto compiled = core_.compile_model(model, device_);
      auto request = compiled.create_infer_request();

      std::vector<Port> inputs;
      std::vector<Port> outputs;
      std::vector<std::string> input_topics;
      std::vector<std::string> output_topics;
      std::size_t index = 0;
      for (const auto & port : compiled.inputs()) {
        Port in;
        in.name = portName(port, "input", index);
        in.topic = uniqueTopic(input_prefix_, in.name, index, input_topics);
        in.shape = staticShape(port);
        in.type = port.get_element_type();
        input_topics.push_back(in.topic);
        inputs.push_back(in);
        ++index;
      }
      index = 0;
      for (const auto & port : compiled.outputs()) {
        Port out;
        out.name = portName(port, "output", index);
        out.topic = uniqueTopic(output_prefix_, out.name, index, output_topics);
        out.shape = staticShape(port);
        out.type = port.get_element_type();
        output_topics.push_back(out.topic);
        outputs.push_back(out);
        ++index;
      }
      if (inputs.empty() || outputs.empty()) {
        error = "model needs at least one input and one output";
        return false;
      }

      {
        std::lock_guard<std::mutex> lock(mutex_);
        ready_ = false;
        compiled_ = compiled;
        request_ = request;
        inputs_ = inputs;
        outputs_ = outputs;
        input_subs_.clear();
        output_pubs_.clear();
        alias_sub_.reset();
        alias_pub_.reset();
      }

      const auto qos = rclcpp::SensorDataQoS();
      std::vector<rclcpp::Publisher<Float32MultiArray>::SharedPtr> output_pubs;
      std::vector<rclcpp::Subscription<Float32MultiArray>::SharedPtr> input_subs;
      for (const auto & out : outputs) {
        output_pubs.push_back(create_publisher<Float32MultiArray>(out.topic, qos));
      }
      rclcpp::Publisher<Float32MultiArray>::SharedPtr alias_pub;
      if (outputs.size() == 1) {
        alias_pub = create_publisher<Float32MultiArray>(output_alias_, qos);
      }
      for (std::size_t i = 0; i < inputs.size(); ++i) {
        input_subs.push_back(create_subscription<Float32MultiArray>(
          inputs[i].topic, qos,
          [this, i](const Float32MultiArray::ConstSharedPtr msg) {onInput(i, msg);}));
      }
      rclcpp::Subscription<Float32MultiArray>::SharedPtr alias_sub;
      if (inputs.size() == 1) {
        alias_sub = create_subscription<Float32MultiArray>(
          input_alias_, qos,
          [this](const Float32MultiArray::ConstSharedPtr msg) {onInput(0, msg);});
      }

      {
        std::lock_guard<std::mutex> lock(mutex_);
        output_pubs_ = std::move(output_pubs);
        input_subs_ = std::move(input_subs);
        alias_pub_ = std::move(alias_pub);
        alias_sub_ = std::move(alias_sub);
        publishIo();
        ready_ = true;
      }
      RCLCPP_INFO(
        get_logger(), "loaded %s on %s, %zu inputs, %zu outputs",
        model_path_.c_str(), device_.c_str(), inputs.size(), outputs.size());
      return true;
    } catch (const std::exception & e) {
      ready_ = false;
      error = e.what();
      return false;
    }
  }

  void onInput(std::size_t index, const Float32MultiArray::ConstSharedPtr & msg)
  {
    std::lock_guard<std::mutex> lock(mutex_);
    if (!ready_ || index >= inputs_.size()) {
      return;
    }
    std::string error;
    if (!matchCount(msg->data.size(), inputs_[index].shape, error)) {
      RCLCPP_WARN_THROTTLE(get_logger(), *get_clock(), 5000, "%s: %s",
        inputs_[index].name.c_str(), error.c_str());
      return;
    }
    inputs_[index].latest = msg->data;
    inputs_[index].have = true;
    for (const auto & in : inputs_) {
      if (!in.have) {
        return;
      }
    }
    infer();
  }

  void infer()
  {
    try {
      for (std::size_t i = 0; i < inputs_.size(); ++i) {
        auto tensor = request_.get_input_tensor(i);
        floatsToTensor(inputs_[i].latest, tensor);
      }
      request_.infer();
      for (std::size_t i = 0; i < outputs_.size(); ++i) {
        std::vector<float> values;
        tensorToFloats(request_.get_output_tensor(i), values);
        auto msg = packFloats(values, outputs_[i].shape);
        output_pubs_[i]->publish(msg);
        if (alias_pub_ && i == 0) {
          alias_pub_->publish(msg);
        }
      }
      ++infers_;
    } catch (const std::exception & e) {
      ready_ = false;
      RCLCPP_ERROR(get_logger(), "infer failed: %s", e.what());
    }
  }

  void publishIo()
  {
    String msg;
    for (const auto & in : inputs_) {
      msg.data += "in " + in.name + " " + typeText(in.type) + " " + shapeText(in.shape) +
        " " + in.topic + "\n";
    }
    for (const auto & out : outputs_) {
      msg.data += "out " + out.name + " " + typeText(out.type) + " " + shapeText(out.shape) +
        " " + out.topic + "\n";
    }
    if (inputs_.size() == 1) {
      msg.data += "in_alias " + input_alias_ + "\n";
    }
    if (outputs_.size() == 1) {
      msg.data += "out_alias " + output_alias_ + "\n";
    }
    io_pub_->publish(msg);
  }

  void waitToReopen()
  {
    const auto until = std::chrono::steady_clock::now() + kReopenEvery;
    while (running_ && rclcpp::ok() && std::chrono::steady_clock::now() < until) {
      std::this_thread::sleep_for(std::chrono::milliseconds(50));
    }
  }

  void logStats()
  {
    const auto t = std::chrono::steady_clock::now();
    const double dt = std::chrono::duration<double>(t - last_stats_time_).count();
    last_stats_time_ = t;
    if (dt <= 0.0) {
      return;
    }
    const uint64_t infers = infers_;
    const uint64_t delta = infers - last_infers_;
    last_infers_ = infers;
    RCLCPP_INFO(
      get_logger(), "%s %.1f infer/s", ready_.load() ? "up" : "down", delta / dt);
  }

  std::string model_path_;
  std::string device_;
  std::string input_prefix_;
  std::string output_prefix_;
  std::string input_alias_;
  std::string output_alias_;
  std::string io_topic_;

  std::atomic<bool> running_{true};
  std::atomic<bool> ready_{false};
  std::atomic<uint64_t> infers_{0};
  std::chrono::steady_clock::time_point last_stats_time_;
  uint64_t last_infers_ = 0;

  ov::Core core_;
  ov::CompiledModel compiled_;
  ov::InferRequest request_;
  std::mutex mutex_;
  std::vector<Port> inputs_;
  std::vector<Port> outputs_;

  rclcpp::Publisher<String>::SharedPtr io_pub_;
  rclcpp::Publisher<Float32MultiArray>::SharedPtr alias_pub_;
  rclcpp::Subscription<Float32MultiArray>::SharedPtr alias_sub_;
  std::vector<rclcpp::Publisher<Float32MultiArray>::SharedPtr> output_pubs_;
  std::vector<rclcpp::Subscription<Float32MultiArray>::SharedPtr> input_subs_;
  rclcpp::TimerBase::SharedPtr stats_timer_;
  std::thread worker_;
};

}  // namespace artemis_ncs2_driver

int main(int argc, char ** argv)
{
  rclcpp::init(argc, argv);
  int code = 0;
  try {
    rclcpp::spin(std::make_shared<artemis_ncs2_driver::Ncs2Node>());
  } catch (const std::exception & e) {
    RCLCPP_FATAL(rclcpp::get_logger("ncs2_driver"), "%s", e.what());
    code = 1;
  }
  rclcpp::shutdown();
  return code;
}
