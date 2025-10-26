# Spider Drop - Bill of Materials (BOM)

## Electronic Components

### 1. ESP32-S2 Feather (Adafruit)
- **Dimensions**: 50.8 × 22.9 mm (2.0" × 0.9")
- **Mounting hole spacing**: 45.72 × 15.24 mm
- **Clearance height needed**: 8mm (components on bottom)
- **Position in enclosure**: Left side [13,13] to [69,28]

### 2. BTS7960 Motor Driver Module
- **Dimensions**: 43 × 43 mm (approximate)
- **Mounting hole spacing**: 40 × 40 mm (M3 holes)
- **Clearance height needed**: 15mm (heat sinks and components)
- **Position in enclosure**: Right side [78,13] to [118,53]

### 3. N20 Encoder Gearmotor (12V 200RPM)
- **Body diameter**: 25mm
- **Body length**: ~45mm
- **Shaft diameter**: 3mm
- **Mounting**: Side-mounted through enclosure wall
- **Clearance needed**: 27mm diameter pass-through

### 4. HC-SR501 PIR Motion Sensor
- **Sensor diameter**: 23mm (Fresnel lens)
- **Board dimensions**: 32 × 24 mm
- **Mounting**: Bottom-mounted (lens facing down)
- **Position**: Centered at [70, 55] (enclosure bottom)

## Mechanical Components

### 5. 3D Printed Enclosure
- **External dimensions**: 140 × 110 × 50 mm
- **Wall thickness**: 3mm
- **Material**: PLA or PETG recommended
- **Mounting posts**: Integrated for all components

### 6. Hardware
- **M2.5 screws**: 4× for ESP32-S2 Feather mounting
- **M3 screws**: 4× for BTS7960 motor driver mounting
- **M3 screws**: 2-4× for motor mounting (depends on motor)

## Consumables

### 7. Wire/String
- **Type**: Thin fishing line or thread
- **Length**: ~12 inches (30cm)
- **Attachment**: Spider or lightweight decoration

### 8. Power Supply
- **Voltage**: 12V DC
- **Current**: 2A minimum (for motor)
- **Connector**: Barrel jack (compatible with ESP32-S2 Feather)

## Component Layout Summary

**Enclosure Internal Layout (140×110×50mm):**
- **Left side**: ESP32-S2 Feather [13,13] to [69,28]
- **Right side**: BTS7960 Motor Driver [78,13] to [118,53]  
- **Center bottom**: PIR sensor at [70,55]
- **Side wall**: N20 motor pass-through
- **Clearances**: Minimum 5mm between components

**Total estimated cost**: ~$40-60 USD (excluding 3D printing)