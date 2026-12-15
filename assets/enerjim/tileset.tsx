<?xml version="1.0" encoding="UTF-8"?>
<tileset version="1.10" tiledversion="1.10.2" name="tileset" tilewidth="32" tileheight="32" tilecount="64" columns="8">
 <image source="tileset.png" width="256" height="256"/>
 <tile id="0">
  <properties>
   <property name="collision" value="solid"/>
  </properties>
 </tile>
 <tile id="1">
  <properties>
   <property name="collision" value="solid"/>
  </properties>
 </tile>
 <tile id="2">
  <properties>
   <property name="collision" value="solid"/>
  </properties>
 </tile>
 <tile id="3">
  <properties>
   <property name="collision" value="solid"/>
  </properties>
 </tile>
 <tile id="4">
  <properties>
   <property name="collision" value="solid"/>
  </properties>
 </tile>
 <tile id="5">
  <properties>
   <property name="collision" value="solid"/>
  </properties>
 </tile>
 <tile id="8">
  <properties>
   <property name="collision" value="solid"/>
  </properties>
 </tile>
 <tile id="9">
  <properties>
   <property name="collision" value="solid"/>
  </properties>
 </tile>
 <tile id="10">
  <properties>
   <property name="collision" value="solid"/>
  </properties>
 </tile>
 <tile id="11">
  <properties>
   <property name="collision" value="solid"/>
  </properties>
 </tile>
 <tile id="12">
  <properties>
   <property name="collision" value="solid"/>
  </properties>
 </tile>
 <tile id="13">
  <properties>
   <property name="collision" value="solid"/>
  </properties>
 </tile>
 <tile id="14">
  <properties>
   <property name="collision" value="solid"/>
  </properties>
 </tile>
 <tile id="15">
  <properties>
   <property name="collision" value="ramp"/>
   <property name="offset" value="0.5"/>
   <property name="slope" value="-0.5"/>
  </properties>
 </tile>
 <tile id="16">
  <properties>
   <property name="collision" value="solid"/>
  </properties>
 </tile>
 <tile id="17">
  <properties>
   <property name="collision" value="solid"/>
  </properties>
 </tile>
 <tile id="18">
  <properties>
   <property name="collision" value="solid"/>
  </properties>
 </tile>
 <tile id="19">
  <properties>
   <property name="collision" value="solid"/>
  </properties>
 </tile>
 <tile id="20">
  <properties>
   <property name="collision" value="solid"/>
  </properties>
 </tile>
 <tile id="21">
  <properties>
   <property name="collision" value="solid"/>
  </properties>
 </tile>
 <tile id="22">
  <properties>
   <property name="collision" value="solid"/>
  </properties>
 </tile>
 <tile id="23">
  <properties>
   <property name="collision" value="ramp"/>
   <property name="slope" value="-0.5"/>
  </properties>
 </tile>
 <tile id="29">
  <properties>
   <property name="collision" value="ramp"/>
   <property name="slope" value="-1"/>
  </properties>
 </tile>
 <tile id="37">
  <properties>
   <property name="collision" value="ramp"/>
   <property name="slope" value="1"/>
  </properties>
 </tile>
 <tile id="38">
  <properties>
   <property name="collision" value="ramp"/>
   <property name="slope" value="0.5"/>
  </properties>
 </tile>
 <tile id="39">
  <properties>
   <property name="collision" value="ramp"/>
   <property name="offset" value="0.5"/>
   <property name="slope" value="0.5"/>
  </properties>
 </tile>
 <tile id="53">
  <properties>
   <property name="collision" value="oneway"/>
  </properties>
 </tile>
 <tile id="54">
  <properties>
   <property name="collision" value="oneway"/>
  </properties>
 </tile>
 <tile id="55">
  <properties>
   <property name="collision" value="oneway"/>
  </properties>
 </tile>
 <wangsets>
  <wangset name="WalkableAreas" type="corner" tile="-1">
   <wangcolor name="Ground" color="#00ff00" tile="-1" probability="1"/>
   <wangcolor name="Air" color="#18d8ff" tile="-1" probability="1"/>
   <wangcolor name="BackWall" color="#0000ff" tile="-1" probability="1"/>
   <wangtile tileid="0" wangid="0,2,0,1,0,2,0,2"/>
   <wangtile tileid="1" wangid="0,2,0,1,0,1,0,2"/>
   <wangtile tileid="2" wangid="0,2,0,2,0,1,0,2"/>
   <wangtile tileid="3" wangid="0,1,0,1,0,1,0,1"/>
   <wangtile tileid="4" wangid="0,1,0,1,0,1,0,1"/>
   <wangtile tileid="6" wangid="0,0,0,1,0,0,0,0"/>
   <wangtile tileid="7" wangid="0,0,0,0,0,1,0,0"/>
   <wangtile tileid="8" wangid="0,1,0,1,0,2,0,2"/>
   <wangtile tileid="9" wangid="0,1,0,1,0,1,0,1"/>
   <wangtile tileid="10" wangid="0,2,0,2,0,1,0,1"/>
   <wangtile tileid="11" wangid="0,1,0,1,0,1,0,2"/>
   <wangtile tileid="12" wangid="0,2,0,1,0,1,0,1"/>
   <wangtile tileid="13" wangid="0,1,0,1,0,1,0,2"/>
   <wangtile tileid="14" wangid="0,2,0,1,0,1,0,1"/>
   <wangtile tileid="16" wangid="0,1,0,2,0,2,0,2"/>
   <wangtile tileid="17" wangid="0,1,0,2,0,2,0,1"/>
   <wangtile tileid="18" wangid="0,2,0,2,0,2,0,1"/>
   <wangtile tileid="19" wangid="0,1,0,1,0,2,0,1"/>
   <wangtile tileid="20" wangid="0,1,0,2,0,1,0,1"/>
   <wangtile tileid="21" wangid="0,1,0,1,0,2,0,1"/>
   <wangtile tileid="22" wangid="0,1,0,2,0,1,0,1"/>
   <wangtile tileid="24" wangid="0,2,0,3,0,2,0,2"/>
   <wangtile tileid="25" wangid="0,2,0,3,0,3,0,2"/>
   <wangtile tileid="26" wangid="0,2,0,2,0,3,0,2"/>
   <wangtile tileid="27" wangid="0,2,0,2,0,2,0,2"/>
   <wangtile tileid="32" wangid="0,3,0,3,0,2,0,2"/>
   <wangtile tileid="33" wangid="0,3,0,3,0,3,0,3"/>
   <wangtile tileid="34" wangid="0,2,0,2,0,3,0,3"/>
   <wangtile tileid="35" wangid="0,3,0,3,0,3,0,2"/>
   <wangtile tileid="36" wangid="0,2,0,3,0,3,0,3"/>
   <wangtile tileid="40" wangid="0,3,0,2,0,2,0,2"/>
   <wangtile tileid="41" wangid="0,3,0,2,0,2,0,3"/>
   <wangtile tileid="42" wangid="0,2,0,2,0,2,0,3"/>
   <wangtile tileid="43" wangid="0,3,0,3,0,2,0,3"/>
   <wangtile tileid="44" wangid="0,3,0,2,0,3,0,3"/>
  </wangset>
 </wangsets>
</tileset>
