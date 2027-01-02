#include "artemis_control/robot_state.hpp"

namespace artemis_control
{

void RobotState::onImu(const sensor_msgs::msg::Imu &)
{
}

void RobotState::onFeet(const std_msgs::msg::Float64MultiArray &)
{
}

void RobotState::onRange(const sensor_msgs::msg::Range &)
{
}

void RobotState::onScan(const sensor_msgs::msg::LaserScan &)
{
}

void RobotState::onJointStates(const sensor_msgs::msg::JointState &)
{
}

void RobotState::onDepth(const sensor_msgs::msg::Image &)
{
}

void RobotState::onThermal(const sensor_msgs::msg::Image &)
{
}

void RobotState::onNcs2Output(const std_msgs::msg::Float32MultiArray &)
{
}

void RobotState::snapshot()
{
}

}  // namespace artemis_control
