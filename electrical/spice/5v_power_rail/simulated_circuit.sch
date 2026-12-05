<Qucs Schematic 26.1.1>
<Properties>
  <View=17,-183,1194,630,1.16228,0,0>
  <Grid=10,10,1>
  <DataSet=simulated_circuit.dat>
  <DataDisplay=simulated_circuit.dpl>
  <OpenDisplay=0>
  <Script=actuator_power_rail.m>
  <RunScript=0>
  <showFrame=0>
  <FrameText0=Title>
  <FrameText1=Drawn By:>
  <FrameText2=Date:>
  <FrameText3=Revision:>
</Properties>
<Symbol>
</Symbol>
<Components>
  <GND * 1 640 130 0 0 0 1>
  <Vdc o_130c_5000_6s1p_xt90_0 1 440 130 -26 -48 0 2 "22.2 V" 1>
  <Vdc o_130c_5000_6s1p_xt90_1 1 610 130 -26 -48 0 2 "22.2 V" 1>
  <R bussmann_jjn_90 1 330 130 -26 -45 0 2 "0.001" 1 "26.85" 0 "0.0" 0 "0.0" 0 "26.85" 0 "european" 0>
  <Switch flipsky_antispark_pro_v3 1 180 130 -26 -41 0 2 "on" 0 "1 ms" 0 "0.0003" 0 "1e12" 0 "26.85" 0 "1e-6" 0 "spline" 0 "SPST" 1>
  <R wire_10awg_1 1 150 170 -93 -26 0 3 "0.00049" 1 "26.85" 0 "0.0" 0 "0.0" 0 "26.85" 0 "US" 0>
  <R wire_10awg_0 1 640 170 15 -26 0 1 "0.00049" 1 "26.85" 0 "0.0" 0 "0.0" 0 "26.85" 0 "US" 0>
  <.DC power_rail_5v 1 150 320 0 31 0 0 "26.85" 0 "0.001" 0 "1 pA" 0 "1 uV" 0 "no" 0 "150" 0 "no" 0 "none" 0 "CroutLU" 0>
</Components>
<Wires>
  <470 130 580 130 "" 0 0 0 "">
  <160 200 160 260 "" 0 0 0 "">
  <210 130 300 130 "" 0 0 0 "">
  <360 130 410 130 "" 0 0 0 "">
  <160 200 640 200 "" 0 0 0 "">
  <640 130 640 140 "" 0 0 0 "">
  <150 130 150 140 "" 0 0 0 "">
  <150 200 150 290 "" 0 0 0 "">
</Wires>
<Diagrams>
</Diagrams>
<Paintings>
</Paintings>
