// Boolean interferences; a correct result is an empty object for each test.
use <enclosure.scad>
test="back_carrier";
module carrier_world(){translate([0,0,15])upper();}
module neck_world(){translate([0,57.6,15])rotate([-90,0,0])neck();}
module collar_world(){translate([0,64.2,15])rotate([-90,0,0])collar_raw();}
if(test=="back_carrier")intersection(){back();carrier_world();}
if(test=="back_neck")intersection(){back();neck_world();}
if(test=="carrier_neck")intersection(){carrier_world();neck_world();}
if(test=="neck_collar")intersection(){neck_world();collar_world();}
if(test=="esp_back")intersection(){back();translate([-13.33,-41.68,4.42])cube([26.66,57.16,1.56]);}
if(test=="esp_carrier")intersection(){carrier_world();translate([-13.35,-48.5,4.4])cube([26.7,64,4.7]);}
if(test=="plug_back")intersection(){back();translate([-12.35,15.5,4.4])cube([11,24,6.8]);}
if(test=="oled_carrier")intersection(){carrier_world();union(){
 translate([-13.73,-44.48,25.17])cube([27.46,27.96,1.16]);
 translate([-13.75,-39.5,26.35])cube([27.5,19,1.8]);
}}
if(test=="usb_neck")intersection(){neck_world();union(){
 translate([-7.55,55.4,12.2])cube([15.1,14.8,1.5]);
 translate([-6,67.5,12.8])cube([12,18.7,4.4]);
}}
if(test=="usb_back")intersection(){back();translate([-7.55,55.4,12.2])cube([15.1,14.8,1.5]);}
if(test=="usb_carrier")intersection(){carrier_world();translate([-7.55,55.4,12.2])cube([15.1,14.8,1.5]);}
if(test=="upper_oled_window")intersection(){upper();upper_lens();}
if(test=="upper_led_window")intersection(){upper();upper_led_lens();}
