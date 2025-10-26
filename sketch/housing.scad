// Retracting Spider – Ceiling Enclosure (v1)
// OpenSCAD — tested to parse/render
$fn = 64;

// -------- Parameters --------
body_length = 140;  // Increased to 140mm to accommodate ESP32 and BTS7960 side by side
body_width  = 110;  // Width for PIR sensor clearance
body_height = 50;
module enclosure() {
    difference() {
        union() {
            box_shell();
            motor_mount_cube();          // Simple cube motor mount
        }
        // Essential cutouts only:
        pir_bottom_hole();              // PIR sensor lens hole
        barrel_jack_cutout();           // Power input
        side_vents();                   // Basic ventilation
        motor_side_pass();              // Motor pass-through
        spider_text();                  // SPIDER text (embossed)
    }
}

wall = 3;

// Motor (JGB25 size by default — adjust for your unit)
motor_body_dia = 27;   // clearance for 25mm gearmotor body (a bit of wiggle)
motor_pass_len = 18;   // how far the circular pass-through cuts into the wall
motor_center_y = body_width/2;
motor_center_z = body_height/2;





// PIR (HC-SR501)
pir_hole_d = 23;

// Barrel jack cutout (simple rectangle)
bj_w = 10; bj_h = 10; bj_t = 5;     // width/height/thickness
bj_pos = [15, body_width - wall - bj_t/2, body_height/2]; // near a long edge

// Vent holes (simple row on one long side)
vent_d = 5;
vent_xs = [20, 40, 60, 80, 100];    // x positions

// Corner mount holes (through bottom)
mount_d = 4;
mount_pts = [
    [10, 10],
    [body_length-10, 10],
    [10, body_width-10],
    [body_length-10, body_width-10]
];

// Components secured with double-sided tape, hot glue, or zip ties
// No mounting posts required - open box design

// Simple motor mount cube
motor_mount_width = 15;    // 15mm width
motor_mount_height = 15;   // 15mm height  
motor_mount_depth = 30;    // 30mm length (increased for better mounting)

// Text labeling
text_size = 12;            // Text height
text_depth = 2.0;          // How deep the text is inset (recessed)
text_font = "Liberation Sans:style=Bold";  // Font style

// -------- Main model --------
module box_shell() {
    difference() {
        // Outer box
        cube([body_length, body_width, body_height], center=false);
        // Hollow it out from bottom
        translate([wall, wall, wall])
            cube([body_length - 2*wall, body_width - 2*wall, body_height - wall], center=false);
    }
}

// Removed mounting post modules - using open box design with components secured by tape/glue



module spider_text() {
    // Embossed "SPIDER" text across the front face
    translate([body_length/2, -text_depth/2, body_height/2]) {
        rotate([90, 0, 0])
            linear_extrude(height = text_depth)
                text("SPIDER", size = text_size, 
                     halign = "center", valign = "center");
    }
}

module motor_mount_cube() {
    // 15x15x30mm cube motor mount with zip tie holes - flush against inner wall
    // Motor shaft passes through wall hole to reach this mount
    translate([body_length - wall - motor_mount_depth, 
               motor_center_y - motor_mount_width/2, 
               wall]) {
        difference() {
            // Main mounting cube
            cube([motor_mount_depth, motor_mount_width, motor_mount_height]);
            
            // Two zip tie holes running left-to-right, spread along motor mount length
            // First zip tie hole (near wall end)
            translate([7, -1, motor_mount_height/2])
                rotate([-90, 0, 0])
                    cylinder(d=4, h=motor_mount_width + 2);
            
            // Second zip tie hole (far end from wall)
            translate([23, -1, motor_mount_height/2])
                rotate([-90, 0, 0])
                    cylinder(d=4, h=motor_mount_width + 2);
        }
    }
}

module motor_mounting_block() {
    // Solid motor mount block - continuous from bottom to motor centerline
    // Positioned to align motor shaft with pass-through hole center
    translate([body_length - wall - motor_mount_depth, 
               motor_center_y - motor_mount_width/2, 
               wall]) {
        
        difference() {
            // Main solid block from bottom to motor centerline
            cube([motor_mount_depth, motor_mount_width, motor_mount_height - wall]);
            
            // Motor body cavity (centered on pass-through hole)
            translate([motor_mount_depth - motor_body_length/2 - 5, 
                      motor_mount_width/2, 
                      motor_mount_height - wall - motor_body_dia/2 - wall]) {
                // Horizontal cylinder for motor body
                rotate([0, 90, 0])
                    cylinder(d = motor_body_dia + 2, h = motor_body_length, center = true);
            }
            
            // Zip tie slots for motor clamping (4 slots around motor cavity)
            // Top slot
            translate([motor_mount_depth - motor_body_length/2 - 5, 
                      motor_mount_width/2 - motor_clamp_slot_width/2, 
                      motor_mount_height - wall - 2])
                cube([motor_body_length, motor_clamp_slot_width, motor_clamp_slot_height]);
            
            // Bottom slot
            translate([motor_mount_depth - motor_body_length/2 - 5, 
                      motor_mount_width/2 - motor_clamp_slot_width/2, 
                      motor_mount_height - wall - motor_body_dia - 4])
                cube([motor_body_length, motor_clamp_slot_width, motor_clamp_slot_height]);
            
            // Side slots
            translate([motor_mount_depth - motor_body_length/2 - 5, 
                      motor_mount_width/2 - motor_body_dia/2 - 4, 
                      motor_mount_height - wall - motor_body_dia/2 - wall - motor_clamp_slot_width/2])
                cube([motor_body_length, motor_clamp_slot_height, motor_clamp_slot_width]);
                
            translate([motor_mount_depth - motor_body_length/2 - 5, 
                      motor_mount_width/2 + motor_body_dia/2 + 2, 
                      motor_mount_height - wall - motor_body_dia/2 - wall - motor_clamp_slot_width/2])
                cube([motor_body_length, motor_clamp_slot_height, motor_clamp_slot_width]);
        }
    }
}

module motor_side_pass() {
    // Circular pass-through hole in right side wall for gearmotor body
    translate([body_length - wall/2, motor_center_y, motor_center_z])
        rotate([0,90,0])
            cylinder(d = motor_body_dia, h = wall + 1, center=true);
}

module pir_bottom_hole() {
    // PIR lens hole on bottom face (centered)
    translate([body_length/2, body_width/2, 0])
        cylinder(d = pir_hole_d, h = wall + 0.5, center=false);
}

module barrel_jack_cutout() {
    // Simple rectangular through-cut for barrel jack collar
    translate([bj_pos[0] - bj_w/2, bj_pos[1] - bj_t/2, bj_pos[2] - bj_h/2])
        cube([bj_w, bj_t, bj_h], center=false);
}

module side_vents() {
    for (xpos = vent_xs)
        translate([xpos, body_width - wall/2, body_height/2])
            rotate([90,0,0])
                cylinder(d = vent_d, h = wall + 1, center=true);
}

module corner_mounts() {
    for (pt = mount_pts)
        translate([pt[0], pt[1], 0])
            cylinder(d = mount_d, h = wall + 2, center=false);
}

// -------- Render --------
enclosure();

// Simple open box design - components secured with tape/glue/zip ties
// Much more practical and eliminates all mounting conflicts!
