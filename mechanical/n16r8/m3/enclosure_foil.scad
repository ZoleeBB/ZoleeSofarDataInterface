// Zolee Sofar Gateway — M3 foil front; based on measured M2, all mm.
// Assembled coordinates: +Y inverter/USB, +Z display, +X right in face view.
// Each exported part is oriented for printing; assembly is at bottom.
$fn=80;
part="back";
eps=.025;
W=50; L=124; R=5; H=30; seam=15; cap=1.2;
wall=2.4; floor=2.4; frame_floor=1.6;
carrier_h=H-cap-seam;
board_w=26.7; board_l=57.2; board_total_l=64; board_usb_y=15.5;
board_y=board_usb_y-board_l/2; board_seat=4.4; board_t=1.6;
led_x=board_w/2-9; led_y=board_usb_y-18.5;
baffle_od=8.6; baffle_id=6.5; baffle_tip_z=seam;
baffle_depth=H-cap-baffle_tip_z;
oled_w=27.5; oled_l=28; oled_y=-30.5; oled_t=1.2;
// Pin edge is -Y, raised glass 5..24, active 5..20 from pin edge.
oled_pin_y=oled_y-oled_l/2;
glass_y=oled_pin_y+14.5;
active_y=oled_pin_y+12.5;
active_w=27.5; active_h=15;
window_w=active_w+.6; window_h=active_h+.6;
// Film seat cut 0.4 mm into the 1.2 mm face: 0.3 mm film + thin adhesive.
foil_w=32.4; foil_h=19; foil_y=active_y+.5; foil_depth=.4;
// Glass front is 1.8 mm ahead of the front of the PCB.
oled_seat=3-oled_t;
sx=18.2; sy=53.0; boss_d=10.5; boss_z=21.5;
pilot_d=3.25; pilot_bottom=7.5;
screw_len=20; screw_head_d=8.3; sink_d=8.6; sink_depth=3.5; clear_d=4.9;
// Neck axial reference: collar lip seats against neck shoulder at z=8.
// Collar outer face z=18.6, USB tip z=28.6 => 10 mm exposed.
// USB-A board from z=-2.2 .. 12.6, width 15.1, t=1.5.
neck_origin_y=L/2-4.4;
neck_face=14.6; collar_z=6.6; collar_h=12;
usb_tip_z=collar_z+collar_h+10;
usb_pcb_front=usb_tip_z-16;
usb_pcb_back=usb_tip_z-30.8;
usb_board_y=neck_origin_y+usb_pcb_back;
usb_pcb_bottom=seam+2.2-5;
usb_pcb_t=1.5;
usb_shell_w=12; usb_shell_h=4.4;

// Geometry utilities
module rr(w,l,r){offset(r=r)square([w-2*r,l-2*r],center=true);}
module rr3(w,l,r,h){linear_extrude(h)rr(w,l,r);}
module y_bore(r,lo,hi,z){translate([0,hi,z])rotate([90,0,0])cylinder(r=r,h=hi-lo);}
module outline_ring(w,l,r,t,h){linear_extrude(h)difference(){rr(w,l,r);rr(w-2*t,l-2*t,r-t);}}
module neck_opening(h,axis_z){
 y_bore(10.3,L/2-wall-.1,L/2+.1,axis_z);
}
module neck_capture(h,axis_z){
 // Housing-only stem capture, keeps old free rotating hollandi.
 intersection(){
  difference(){y_bore(10.35,L/2-1.7,L/2-.2,axis_z);y_bore(9.5,L/2-1.75,L/2-.15,axis_z);}
  rr3(W,L,R,h);
 }
}
module tub(h,base,axis_z){
 difference(){
  rr3(W,L,R,h);
  translate([0,0,base])rr3(W-2*wall,L-2*wall,R-wall,h-base+eps);
  neck_opening(h,axis_z);
 }
 neck_capture(h,axis_z);
}
// Edge clip: ledge supports PCB, tip engages only outside 0.4 mm of edge.
// Root and riser share volume; the board can be gently pressed in.
// y positions at pad-free ends/edge strips, no component or antenna contact.
module clip(x,y,side=1,seat=4.4,pcb=1.6,w=3.1,base=floor,hook=.42){
 translate([x,y,0])scale([side,1,1]){
  translate([0,-w/2,base-eps])cube([1.35,w,seat+pcb+.95-base+eps]);
  translate([-.75,-w/2,seat-.75])cube([2.10,w,.75]);
  translate([0,w/2,0])rotate([90,0,0])linear_extrude(w)
   polygon([[0,seat+pcb+.15],[-hook-.25,seat+pcb+.15],[-hook-.25,seat+pcb+.42],[.25,seat+pcb+1.25],[1.35,seat+pcb+1.25],[1.35,seat+pcb+.15]]);
 }
}
// OLED clip stems move outward 1 mm. Wider inward seat and tapered
// latch retain 0.20 mm of the PCB edge, instead of eliminating retention.
// Low root gussets replace the user's tall blocks on the front only.
module oled_clip(side,y){
 scale([side,1,1])translate([oled_w/2+.25+1,y,0]){
  w=2.5;
  translate([0,-w/2,frame_floor-eps])cube([1.35,w,oled_seat+oled_t+.95-frame_floor+eps]);
  translate([-2.05,-w/2,oled_seat-.75])cube([3.4,w,.75]);
  translate([0,w/2,0])rotate([90,0,0])linear_extrude(w)
   polygon([[0,oled_seat+oled_t+.15],[-1.45,oled_seat+oled_t+.15],[-1.45,oled_seat+oled_t+.35],[.25,oled_seat+oled_t+1.25],[1.35,oled_seat+oled_t+1.25],[1.35,oled_seat+oled_t+.15]]);
  // Brace only the root, leaving the upper spring arm free.
  translate([.65,-2.5,frame_floor-eps])cube([4.1,5,.95+eps]);
 }
}
module rear_bosses(){
 for(x=[-sx,sx],y=[-sy,sy])translate([x,y,0])
 difference(){cylinder(d=boss_d,h=boss_z);
  translate([0,0,pilot_bottom])cylinder(d=pilot_d,h=boss_z-pilot_bottom+eps);
  translate([0,0,boss_z-.85])cylinder(d1=pilot_d,d2=4.3,h=.85+eps);
 }
}
// End-stop pair keeps the ESP board from moving axially, away from antenna,
// USB-C receptacles and connectors; lower stops on PCB corners only.
module esp_stops(){
 for(x=[-board_w/2+1.4,board_w/2-1.4]){
  // COM plug extends past the left corner: no stop on that side.
  if(x>0)translate([x-1.2,board_usb_y+.30,floor-eps])cube([2.4,1.3, board_seat+board_t-.25-floor+eps]);
  translate([x-1.2,board_usb_y-board_l-1.55,floor-eps])cube([2.4,1.3,board_seat+board_t-.25-floor+eps]);
 }
}
module usb_backstop(){
 // Stops on the two outside corners of the 15.1 mm board at its rear edge;
 // wire access in the middle; pads and solder clear of the support.
 for(s=[-1,1]){
  translate([s*6.65-1.0,usb_board_y-1.65,floor-eps])cube([2,1.25,usb_pcb_bottom+usb_pcb_t-.2-floor+eps]);
 }
}
// Cable retention: raised horn pair, cable slides through centre, held by tie.
module cable_guides(){
 for(s=[-1,1])translate([s*5.8-1.3,45,floor-eps])
 difference(){cube([2.6,6,6]);translate([-eps,1.25,2.4])cube([2.6+2*eps,3.5,2.0]);}
}
module back(){
 difference(){
 union(){
  tub(seam,floor,seam);rear_bosses();
  // Slender edge contacts spaced clear of chip and connector.
  for(s=[-1,1],p=[-18.0,16.0])clip(s*(board_w/2+.25),board_y+p,s,board_seat,board_t,3.1);
  esp_stops();usb_backstop();cable_guides();
  for(s=[-1,1])translate([s*(W/2-1.2)-.5,-42.6,seam-eps])cube([1.0,85.2,.55+eps]);
 }

 }
}
// Carrier is authored inward from cap, then flipped and fused into the upper shell.
// Its wide supporting apertures let the actual OLED glass approach cap.
module carrier_screw_guides(){
 for(x=[-sx,sx],y=[-sy,sy])translate([x,y,0])
 cylinder(d=boss_d+0.15,h=H-cap-boss_z-.25);
}
module screw_sink_local(){
 // Local front carrier z=0 is the inner cap plane.
 d0=sink_d-(sink_d-clear_d)*cap/sink_depth;
 for(x=[-sx,sx],y=[-sy,sy])translate([x,y,0]){
  translate([0,0,-eps])cylinder(d1=d0,d2=clear_d,h=sink_depth-cap+eps);
  translate([0,0,sink_depth-cap-eps])cylinder(d=clear_d,h=carrier_h+eps);
  // clearance around boss protruding above rear seam
  translate([0,0,H-cap-boss_z-.05])cylinder(d=boss_d+.45,h=carrier_h+eps);
 }
}
module carrier_nominal(cut_screw=true){
 difference(){
 union(){
  tub(carrier_h,frame_floor,carrier_h); // neck axis on seam
  carrier_screw_guides();
  for(s=[-1,1],p=[-11.65,11.65])oled_clip(s,oled_y+p);
  // Two short PCB end guides at free corners, avoids FPC and solder row.
  for(x=[-10.7,10.7],s=[-1,1])
    translate([x-1.1,oled_y+s*(oled_l/2+.90)-.6,frame_floor-eps])cube([2.2,1.2,oled_seat+oled_t-.2-frame_floor+eps]);
  // Opaque baffle only; cap underneath is the clear LED window.
  translate([led_x,led_y,0])cylinder(d=baffle_od,h=baffle_depth);

 }
 // Glass body aperture: 27.5 x 19 mm, leave 0.3 mm each side.
 translate([0,glass_y,-eps])rr3(oled_w+.6,19+.6,.5,frame_floor+2*eps);
 translate([led_x,led_y,-eps])cylinder(d=baffle_id,h=baffle_depth+2*eps);
 if(cut_screw)screw_sink_local();
 // Upper rim groove receives the short rear tongue; the rim itself is flat on bed.
 for(s=[-1,1])translate([s*(W/2-1.2)-.7,-43,carrier_h-.75])cube([1.4,86,.75+eps]);
 // Slightly flared entry admits LED light while retaining opaque walls.
 translate([led_x,led_y,baffle_depth-1.2])cylinder(d1=baffle_id,d2=7.2,h=1.2+eps);
 }
}
module carrier(){mirror([1,0,0])carrier_nominal();}
module oled_window_2d(){translate([0,active_y])rr(window_w,window_h,.55);}
module led_window_2d(){translate([led_x,led_y])circle(d=baffle_id);}
module cap_sinks(){
 d0=sink_d-(sink_d-clear_d)*cap/sink_depth;
 for(x=[-sx,sx],y=[-sy,sy])translate([x,y,-eps])cylinder(d1=d0,d2=sink_d,h=cap+2*eps);
}
module face(cut_screw=true){
 difference(){
 rr3(W,L,R,cap);
 translate([0,0,-eps])linear_extrude(cap+2*eps){oled_window_2d();led_window_2d();}
 if(cut_screw)cap_sinks();
 // An actual recessed engraving, not coloured text or raised features.
 for(i=[0:1])translate([0,27-i*6,cap-.5])linear_extrude(.5+eps)
 text(i==0?"Zolee Sofar":"Gateway",size=4.1,font="DejaVu Sans:style=Bold",halign="center",valign="center");
 }
}
module lens(){linear_extrude(cap)oled_window_2d();}
module led_lens(){linear_extrude(cap)led_window_2d();}
module upper(){
 difference(){
 union(){
  translate([0,0,carrier_h])mirror([0,0,1])carrier_nominal(false);
  translate([0,0,carrier_h])face(false);
 }
 // Subtract the same optical profiles after fusion to keep material interfaces exact.
 translate([0,0,carrier_h-eps])linear_extrude(cap+2*eps){oled_window_2d();led_window_2d();}
 // Rectangular foil recess, accessible from inside, with 0.8 mm outer lip.
 translate([-foil_w/2,foil_y-foil_h/2,carrier_h-frame_floor-eps])
 cube([foil_w,foil_h,frame_floor+foil_depth+eps]);
 // Keep identical head clearance through the now-unified shell.
 // Cone from inner carrier opening to the outer flat head plane.

 for(x=[-sx,sx],y=[-sy,sy]){
  translate([x,y,-eps])cylinder(d=clear_d,h=carrier_h+cap+2*eps);
  translate([x,y,-eps])cylinder(d=boss_d+.45,h=boss_z-seam+.05+eps);
  translate([x,y,carrier_h+cap-sink_depth-eps])
   cylinder(d1=clear_d-(sink_d-clear_d)*eps/sink_depth,
     d2=sink_d+(sink_d-clear_d)*eps/sink_depth,h=sink_depth+2*eps);
 }

 }
}
module upper_lens(){translate([0,0,carrier_h])lens();}
module upper_text(){
 for(i=[0:1])translate([0,27-i*6,carrier_h+cap-.5])linear_extrude(.5)
 text(i==0?"Zolee Sofar":"Gateway",size=4.1,font="DejaVu Sans:style=Bold",halign="center",valign="center");
}
module upper_led_lens(){translate([0,0,carrier_h])led_lens();}
// Retaining collar is placed on the neck from its CASE side first.
// The 20.6 mm retaining bore slides over the 20 mm stem, stops at D22 flange.
// Same exterior and mating tabs as the previous measured collar prototype.
module hexclip(){intersection(){circle(r=30/sqrt(3),$fn=6);circle(d=32.5);}}
module collar_raw(id=23.2){
 union(){
 difference(){
  linear_extrude(collar_h)hexclip();
  translate([0,0,-eps])cylinder(d=20.6,h=1.4+eps);
  translate([0,0,1.4])cylinder(d=id,h=collar_h-1.4+eps);
 }
 for(a=[0,180])rotate([0,0,a])translate([id/2-1.1,-1.5,10.5])cube([1.5,3,1]);
 }
}
module collar(id=23.2){translate([0,0,collar_h])rotate([180,0,0])collar_raw(id);}
module usb_slot(h){
 // Local neck Y points toward back of case (-Z). Stepped cross-section
 // permits the wide PCB while keeping adequate radial material at groove.
 // Shell and solder envelope 12.6 x 6.6, PCB channel 15.7 x 2.4.
 translate([-6.3,-2.5,-eps])cube([12.6,6.6,h+eps]);
 translate([-7.85,.85,-eps])cube([15.7,2.35,h+eps]);
}
module neck(){
 difference(){
 union(){
  cylinder(d=20,h=2.6);
  translate([0,0,2.6])cylinder(d=18.6,h=1.8);
  translate([0,0,4.4])cylinder(d=20,h=neck_face-4.4);
  translate([0,0,8])cylinder(d=22,h=1.4);
 }
 // PCB seats against the step at its forward edge; +/-0.15 mm clearance.
 usb_slot(usb_pcb_front+.15);
 translate([-6.25,-2.45,usb_pcb_front+.15-eps])cube([12.5,4.9,neck_face-usb_pcb_front-.15+2*eps]);
 translate([0,0,neck_face-.85])difference(){
  cylinder(d=18.8,h=.85+eps);translate([0,0,-eps])cylinder(d=15.6,h=.85+3*eps);
 }
 }
}
// assembly and component envelopes (visual, not printed)
module esp_envelope(){
 color("#17544b")translate([-board_w/2,board_usb_y-board_l,board_seat])cube([board_w,board_l,board_t]);
 color("#344448")translate([-9.7,board_usb_y-board_total_l,board_seat+board_t])cube([19.4,31,1.3]);
 color("silver")translate([-9.7,board_usb_y-board_l,board_seat+board_t])cube([19.4,24,3.1]);
 color("orange")translate([led_x,led_y,board_seat+board_t+1])cube([4.8,4.8,2],center=true);
 color("#333333")translate([-board_w/2+1,board_usb_y,board_seat])cube([11,24,6.8]);
}
module oled_envelope(){
 color("#346ca1")translate([-oled_w/2,oled_pin_y,H-cap-oled_seat-oled_t])cube([oled_w,oled_l,oled_t]);
 color("#151a21")translate([-oled_w/2,oled_pin_y+5,H-cap-(3-oled_t)])cube([oled_w,19,3-oled_t]);
}
module usb_envelope(){
 color("silver")translate([-6,neck_origin_y+usb_tip_z-18.7,seam-2.2])cube([12,18.7,4.4]);
 color("#2e8757")translate([-7.55,usb_board_y,usb_pcb_bottom])cube([15.1,14.8,usb_pcb_t]);
}
module assembly(explode=0){
 color("#363d43")back();
 color("#424b52")translate([0,0,seam+explode])upper();
 color("#b9e8f4",.7)translate([0,0,seam+explode]){
  translate([-16,foil_y-9.3,carrier_h])cube([32,18.6,.3]);
  upper_led_lens();
 }
 color("white")translate([0,0,seam+explode])upper_text();
 color("#444a50")translate([0,neck_origin_y,seam])rotate([-90,0,0])neck();
 color("#2f3337")translate([0,neck_origin_y+collar_z,seam])rotate([-90,0,0])collar_raw();
 esp_envelope();oled_envelope();usb_envelope();
}

assert(abs(usb_tip_z-(collar_z+collar_h)-10)<.001);
assert(board_usb_y-64>-L/2+wall+5);
assert(usb_board_y-(board_usb_y+24)>12);
assert(led_y>oled_y+oled_l/2+baffle_od/2);
assert(H-cap-oled_seat-oled_t-2 > board_seat+6.8+3);
assert(H-screw_len>pilot_bottom);
assert(boss_z-(H-screw_len)>10);
if(part=="back")back();
else if(part=="upper")upper();
else if(part=="upper_text")upper_text();
else if(part=="upper_lens")upper_lens();
else if(part=="upper_led_lens")upper_led_lens();
else if(part=="neck")neck();
else if(part=="collar")collar();
else if(part=="collar_tight")collar(23.0);
else if(part=="collar_loose")collar(23.4);
else if(part=="assembly")assembly();
else if(part=="exploded")assembly(20);
