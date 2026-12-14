// Zolee Sofar Data Interface - mechanical prototype, units mm.
// Axis y of enclosure points to inverter; neck parts use +z toward inverter.
$fn=96;
part="back";
W=36; L=80; R=4; H=12; wall=2.4; floor=2.4; eps=0.02;
oled_w=27.3; oled_l=27.8; oled_y=2;
module rr(w,l,r){offset(r=r) square([w-2*r,l-2*r],center=true);}
module rr3(w,l,r,h){linear_extrude(h) rr(w,l,r);}
module y_bore(r,lo,hi){translate([0,hi, H])rotate([90,0,0])cylinder(r=r,h=hi-lo);}
module neck_cut(){
  y_bore(10.3, L/2-wall-eps,L/2+eps);
  // narrower retaining rib, alternating groove in the neck holds it axially.
}
module neck_rib(){
 intersection(){
  difference(){y_bore(11.25,38.05,39.1);y_bore(9.12,38.03,39.12);}
  rr3(W,L,R,H);
 }
}
module shell(){
 difference(){
  rr3(W,L,R,H);
  translate([0,0,floor])rr3(W-2*wall,L-2*wall,R-wall,H-floor+eps);
  neck_cut();
 }
 neck_rib();
}
// Clip stems are intentionally thin, snap over PCB edges; dimensions subject to physical fit.
// Lower shelf sets PCB elevation; 45-degree lead-in and undercut.
module clip(x,y,side=1,seat=4,pcb=1.6,w=3.6){
 translate([x,y,0]) scale([side,1,1]) {
  translate([0,-w/2,floor-eps])cube([1.25,w,seat+pcb+1.25-floor+eps]);
  translate([-0.65,-w/2,seat-0.9])cube([1.88,w,0.9]);
  translate([0,w/2,0])rotate([90,0,0])linear_extrude(w)
   polygon([[0,seat+pcb+0.25],[-0.65,seat+pcb+0.25],[-0.65,seat+pcb+0.65],[0.2,seat+pcb+1.25],[1.25,seat+pcb+1.25],[1.25,seat+pcb+0.25]]);
 }
}
module clips(w,l,y,seat=4,pcb=1.6){
 for(s=[-1,1],p=[-1,1])clip(s*(w/2+0.22),y+p*(l/2-3),s,seat,pcb);
 // End stops, seated below exposed electronics.
 for(s=[-1,1])translate([-3,y+s*(l/2+0.3)-0.6,floor-eps])cube([6,1.2,seat-floor+0.35]);
}
module bosses(front=false){
 for(x=[-13.2,13.2],y=[-33,32])translate([x,y,0])
 difference(){cylinder(d=5.8,h=H);translate([0,0,front?-eps:floor])cylinder(d=front?2.9:2.05,h=H+eps);}
}
module back(){
 difference(){
 union(){
 shell();bosses();
 // XIAO (21 x 17.8) and HW-027 estimated 16 x 10 carrier (check after delivery).
 clips(17.8,21,-22,4.0);
 clips(16,12,4,4.0);
 // raised USB support/snap ledges, behind connector stem, nominal panel width 15
 for(s=[-1,1],p=[28,32])clip(s*(15/2+0.22),p,s,8.0,1.6,3);
 translate([-3,25.2,floor-eps])cube([6,1.2,5.8]);
 // antenna flat zone near bottom, keep free of metal
 }
 // Shallow continuous gasket bead channel, interrupted only at neck feedthrough.
 translate([0,0,H-0.55])linear_extrude(0.55+eps)difference(){
 rr(W-1.1,L-1.1,R-0.55);
 rr(W-3.5,L-3.5,R-1.75);
 }
 }
}
module front(){
 difference(){
 union(){shell();bosses(true);clips(oled_w,oled_l,oled_y,5.1,1.2);}
 // clear panel is inset into outer face; window larger than visible OLED area.
 translate([0,oled_y,-eps])rr3(29.5,21.5,1.4,0.8+eps);
 translate([0,oled_y,-eps])rr3(24.4,16.4,0.9,floor+2*eps);
 for(x=[-13.2,13.2],y=[-33,32]){
  translate([x,y,-eps])cylinder(d=2.9,h=H+2*eps);
  translate([x,y,-eps])cylinder(d=5.4,h=1.4+eps);
 }
 }
}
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
module lens(){translate([0,oled_y,0])rr3(29.5,21.5,1.4,0.8);}
if(part=="back")back();
else if(part=="front")front();
else if(part=="collar")collar();
else if(part=="collar_loose")collar(23.4);
else if(part=="collar_tight")collar(23.0);
else if(part=="neck")neck();
else if(part=="lens")lens();
