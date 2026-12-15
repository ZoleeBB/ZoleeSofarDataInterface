// HESTORE 100.481.20 N16R8 - dimensional FIT PROTOTYPE, mm.
// Back: component face toward viewer, USB-C ports toward +Y (inverter).
// Front printed face down, flip around Y to assemble (x is mirrored).
$fn=96;
part="back";
W=44; L=118; R=5; H=15; wall=2.4; floor=2.4; eps=0.02;
board_w=28; board_l=57; board_y=-14; board_seat=4.8; board_thick=1.6;
// provisional position from similar YD board layout; measure on actual HESTORE unit!
led_board_x=7.5; led_from_usb_edge=9; 
led_x=-led_board_x; led_y=board_y+board_l/2-led_from_usb_edge;
light_depth=15.0; // keep guide tip above components; verify gap after delivery
oled_w=27.3; oled_l=27.8; oled_y=-25; oled_seat=5.1;
module rr(w,l,r){offset(r=r)square([w-2*r,l-2*r],center=true);}
module rr3(w,l,r,h){linear_extrude(h)rr(w,l,r);}
module y_bore(r,lo,hi){translate([0,hi,H])rotate([90,0,0])cylinder(r=r,h=hi-lo);}
module shell(){
 difference(){
  rr3(W,L,R,H);
  translate([0,0,floor])rr3(W-2*wall,L-2*wall,R-wall,H-floor+eps);
  y_bore(10.3,L/2-wall-eps,L/2+eps);
 }
 intersection(){
  difference(){y_bore(11.25,L/2-1.95,L/2-.9);y_bore(9.12,L/2-1.97,L/2-.88);}
  rr3(W,L,R,H);
 }
}
module clip(x,y,side=1,seat=4,pcb=1.6,w=3.6){
 translate([x,y,0])scale([side,1,1]){
  translate([0,-w/2,floor-eps])cube([1.25,w,seat+pcb+1.25-floor+eps]);
  translate([-.65,-w/2,seat-.9])cube([1.88,w,.9]);
  translate([0,w/2,0])rotate([90,0,0])linear_extrude(w)
   polygon([[0,seat+pcb+.25],[-.65,seat+pcb+.25],[-.65,seat+pcb+.65],[.2,seat+pcb+1.25],[1.25,seat+pcb+1.25],[1.25,seat+pcb+.25]]);
 }
}
module bosses(front=false){
 for(x=[-17,17],y=[-51,51])translate([x,y,0])
 difference(){cylinder(d=5.8,h=H);translate([0,0,front?-eps:floor])cylinder(d=front?2.9:2.05,h=H+eps);}
}
module back(){
 difference(){
  union(){
   shell();bosses();
   // Supports on long PCB edges, avoid antenna and USB connector area.
   for(s=[-1,1],p=[-.28,.28])clip(s*(board_w/2+.24),board_y+p*board_l,s,board_seat,board_thick,4);
   // Adjustable end-stop pair at lower edge of PCB, below antenna/PCB surface.
   for(s=[-1,1])translate([s*(board_w/2-2)-1.5,board_y-board_l/2-1.2,floor-eps])cube([3,1.1,board_seat-floor+.3]);
   // Cable restraint tabs: route the USB-A to USB-C pigtail in the larger top cavity.
   for(x=[-8,8])translate([x-2,36,floor-eps])difference(){cube([4,8,7]);translate([-eps,2,3])cube([4+2*eps,4,2.4]);}
   // USB-A breakout board retention by the measured neck (same clip concept).
   for(s=[-1,1],p=[48,52])clip(s*(15/2+.22),p,s,H-4,1.6,3);
  }
  translate([0,0,H-.55])linear_extrude(.55+eps)difference(){rr(W-1.1,L-1.1,R-.55);rr(W-3.5,L-3.5,R-1.75);}
 }
}
module front(){
 difference(){
  union(){
   shell();bosses(true);
   for(s=[-1,1],p=[-1,1])clip(s*(oled_w/2+.22),oled_y+p*(oled_l/2-3),s,oled_seat,1.2);
   for(s=[-1,1])translate([-3,oled_y+s*(oled_l/2+.3)-.6,floor-eps])cube([6,1.2,oled_seat-floor+.35]);
   // Opaque baffle isolates RGB from OLED and other onboard LEDs.
   translate([led_x,led_y,floor-eps])cylinder(d=9.4,h=light_depth-floor+eps);
  }
  translate([0,oled_y,-eps])rr3(29.5,21.5,1.4,.8+eps);
  translate([0,oled_y,-eps])rr3(24.4,16.4,.9,floor+2*eps);
  translate([led_x,led_y,-eps])cylinder(d=8.0,h=.8+eps);
  translate([led_x,led_y,-eps])cylinder(d=6.0,h=light_depth+2*eps);
  for(x=[-17,17],y=[-51,51]){
   translate([x,y,-eps])cylinder(d=2.9,h=H+2*eps);
   translate([x,y,-eps])cylinder(d=5.4,h=1.4+eps);
  }
 }
}
module lens(){translate([0,oled_y,0])rr3(29.5,21.5,1.4,.8);}
module lightpipe(){translate([led_x,led_y,0])union(){cylinder(d=8,h=.8);translate([0,0,.8-eps])cylinder(d=6,h=light_depth-.8+eps);}}
// 30 mm across flats, 32.5 mm maximum diameter, two same-level tabs.
// z=0 = case side, z=12 = inverter side. Bottom retaining lip is a prototype assumption.
module hexclip(){intersection(){circle(r=30/sqrt(3),$fn=6);circle(d=32.5);}}
module collar_raw(id=23.2){
 difference(){
  linear_extrude(12)hexclip();
  translate([0,0,-eps])cylinder(d=20.6,h=1.4+eps);
  translate([0,0,1.4-eps])cylinder(d1=20.6,d2=id,h=1.5+eps);
  translate([0,0,2.9-eps])cylinder(d=id,h=9.1+2*eps);
 }
 for(a=[0,180])rotate([0,0,a])translate([id/2-1.1,-1.5,10.5])
 cube([1.5,3,1]);
}
module collar(id=23.2){translate([0,0,12])rotate([180,0,0])collar_raw(id);}
module neck(){
 // Lower stem inserts through split housing, not glued to collar.
 translate([0,0,5])
 difference(){
 union(){
  translate([0,0,-5])cylinder(d=20,h=2.6);
  translate([0,0,-2.4])cylinder(d=17.6,h=1.8);
  translate([0,0,-0.6])cylinder(d=20,h=6.6);
  translate([0,0,3])cylinder(d=22.0,h=1.4);
 }
 // feedthrough sized for breakout board and plug. Seal around actual plug after fit.
 translate([-7.8,-3.3,-5-eps])cube([15.6,6.6,9.5+eps]);
 translate([-6.25,-2.45,4.5-eps])cube([12.5,4.9,1.5+2*eps]);
 // provisional axial O-ring groove; 16 x 1.2 mm ring, confirm actual mating face.
 translate([0,0,5.15])difference(){cylinder(d=18.8,h=0.85+eps);translate([0,0,-eps])cylinder(d=15.6,h=0.85+3*eps);}

 }
}

if(part=="back")back();
else if(part=="front")front();
else if(part=="lens")lens();
else if(part=="lightpipe")lightpipe();
else if(part=="collar")collar();
else if(part=="collar_loose")collar(23.4);
else if(part=="collar_tight")collar(23.0);
else if(part=="neck")neck();
