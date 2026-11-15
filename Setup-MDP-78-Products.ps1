
param(
    [string]$Root = "D:\MDP-Medical-IoT"
)

$ErrorActionPreference = "Stop"

# Format: Division|Product ID|Product name
$Catalogue = @'
01_Patient_Monitoring|MDP-P01|Sepsis Early Warning Bedside Monitor
01_Patient_Monitoring|MDP-P02|Multiparameter Patient Monitor
01_Patient_Monitoring|MDP-P03|Wearable Patient Monitor
01_Patient_Monitoring|MDP-P04|Portable ECG Holter Monitor
01_Patient_Monitoring|MDP-P05|Connected Blood Pressure Monitor
01_Patient_Monitoring|MDP-P06|Fingertip Pulse Oximeter
01_Patient_Monitoring|MDP-P07|Connected Respiratory Monitor
01_Patient_Monitoring|MDP-P08|12 Lead ECG Machine
01_Patient_Monitoring|MDP-P09|Capnograph
01_Patient_Monitoring|MDP-P10|Ambulatory Blood Pressure Monitor
01_Patient_Monitoring|MDP-P11|Continuous Glucose Monitor
01_Patient_Monitoring|MDP-P12|Sleep Apnea Monitor
01_Patient_Monitoring|MDP-P13|Transcutaneous CO2 Monitor
01_Patient_Monitoring|MDP-P14|Cerebral Oximeter

02_Medical_Diagnostics_Laboratory|MDP-D01|Digital Stethoscope
02_Medical_Diagnostics_Laboratory|MDP-D02|Connected Spirometer
02_Medical_Diagnostics_Laboratory|MDP-D03|Connected Glucose Meter
02_Medical_Diagnostics_Laboratory|MDP-D04|Digital Thermometers
02_Medical_Diagnostics_Laboratory|MDP-D05|Hemoglobinometer
02_Medical_Diagnostics_Laboratory|MDP-D06|HbA1c Analyzer
02_Medical_Diagnostics_Laboratory|MDP-D07|Blood Gas Electrolyte Analyzer
02_Medical_Diagnostics_Laboratory|MDP-D08|Lactate Meter
02_Medical_Diagnostics_Laboratory|MDP-D09|Coagulation INR Analyzer
02_Medical_Diagnostics_Laboratory|MDP-D10|Automated Urinalysis Analyzer
02_Medical_Diagnostics_Laboratory|MDP-D11|Multipurpose Rapid Test Reader
02_Medical_Diagnostics_Laboratory|MDP-D12|CRP Procalcitonin Analyzer
02_Medical_Diagnostics_Laboratory|MDP-D13|Portable Ultrasound Scanner
02_Medical_Diagnostics_Laboratory|MDP-D14|Portable Hematology Analyzer
02_Medical_Diagnostics_Laboratory|MDP-D15|Portable Clinical Chemistry Analyzer
02_Medical_Diagnostics_Laboratory|MDP-D16|Digital Otoscope
02_Medical_Diagnostics_Laboratory|MDP-D17|Digital Ophthalmoscope Fundus Camera
02_Medical_Diagnostics_Laboratory|MDP-D18|Digital Dermatoscope
02_Medical_Diagnostics_Laboratory|MDP-D19|Handheld Bilirubinometer
02_Medical_Diagnostics_Laboratory|MDP-D20|Audiometer Tympanometer

03_Maternal_Neonatal_Care|MDP-M01|Maternal Fetal Monitor
03_Maternal_Neonatal_Care|MDP-M02|Neonatal Patient Monitor
03_Maternal_Neonatal_Care|MDP-M03|Smart Incubator Monitor
03_Maternal_Neonatal_Care|MDP-M04|Neonatal Phototherapy Monitor
03_Maternal_Neonatal_Care|MDP-M05|Handheld Fetal Doppler
03_Maternal_Neonatal_Care|MDP-M06|Neonatal Radiant Warmer
03_Maternal_Neonatal_Care|MDP-M07|Neonatal Transport Incubator
03_Maternal_Neonatal_Care|MDP-M08|Neonatal Apnea Monitor
03_Maternal_Neonatal_Care|MDP-M09|Neonatal Phototherapy System
03_Maternal_Neonatal_Care|MDP-M10|Newborn Hearing Screener

04_Home_Wearable_Healthcare|MDP-H01|Fall Detection Device
04_Home_Wearable_Healthcare|MDP-H02|Smart Medication Dispenser
04_Home_Wearable_Healthcare|MDP-H03|Connected Weighing Scale
04_Home_Wearable_Healthcare|MDP-H04|Home Remote Patient Monitoring Kit

05_Emergency_Respiratory_Care|MDP-E01|Automated External Defibrillator
05_Emergency_Respiratory_Care|MDP-E02|Critical Care Transport Ventilator
05_Emergency_Respiratory_Care|MDP-E03|CPAP BiPAP Device
05_Emergency_Respiratory_Care|MDP-E04|Medical Oxygen Concentrator
05_Emergency_Respiratory_Care|MDP-E05|Portable Medical Suction Machine

06_Surgical_Infusion_Therapy|MDP-T01|Volumetric Infusion Pump
06_Surgical_Infusion_Therapy|MDP-T02|Syringe Infusion Pump
06_Surgical_Infusion_Therapy|MDP-T03|Patient Controlled Analgesia Pump
06_Surgical_Infusion_Therapy|MDP-T04|Blood Fluid Warmer
06_Surgical_Infusion_Therapy|MDP-T05|Anesthesia Workstation
06_Surgical_Infusion_Therapy|MDP-T06|Electrosurgical Generator
06_Surgical_Infusion_Therapy|MDP-T07|Connected Insulin Pump

07_Rehabilitation_Assistive_Technology|MDP-R01|TENS NMES Therapy Unit
07_Rehabilitation_Assistive_Technology|MDP-R02|Smart Prosthetic Hand
07_Rehabilitation_Assistive_Technology|MDP-R03|Smart Orthosis
07_Rehabilitation_Assistive_Technology|MDP-R04|Gait Balance Assessment System
07_Rehabilitation_Assistive_Technology|MDP-R05|Connected Wheelchair

08_Hospital_Medical_Infrastructure|MDP-I01|Infusion Equipment Monitor
08_Hospital_Medical_Infrastructure|MDP-I02|Oxygen Equipment Monitor
08_Hospital_Medical_Infrastructure|MDP-I03|Smart Cold Chain Monitor
08_Hospital_Medical_Infrastructure|MDP-I04|Medical Equipment Tracking System
08_Hospital_Medical_Infrastructure|MDP-I05|Smart Autoclave Monitor
08_Hospital_Medical_Infrastructure|MDP-I06|Blood Bank Storage Monitor
08_Hospital_Medical_Infrastructure|MDP-I07|Medical Gas Pipeline Monitor
08_Hospital_Medical_Infrastructure|MDP-I08|Dialysis Water Quality Monitor
08_Hospital_Medical_Infrastructure|MDP-I09|Smart Hospital Bed
08_Hospital_Medical_Infrastructure|MDP-I10|Intelligent Nurse Call System
08_Hospital_Medical_Infrastructure|MDP-I11|Operating Theatre Environment Monitor
08_Hospital_Medical_Infrastructure|MDP-I12|Surgical Instrument Tracking System
08_Hospital_Medical_Infrastructure|MDP-I13|Laboratory Equipment Monitoring System
'@

# Standard folders inside each product.
$Subfolders = @(
    "01_Product_Requirements",
    "02_System_Architecture",
    "03_Electronics",
    "03_Electronics\01_Schematic",
    "03_Electronics\02_PCB",
    "03_Electronics\03_KiCad_Project",
    "03_Electronics\04_Footprints",
    "03_Electronics\05_Symbols",
    "03_Electronics\06_3D_Component_Models",
    "03_Electronics\07_Board_3D_Models",
    "03_Electronics\08_Datasheets",
    "03_Electronics\09_BOM",
    "04_Mechanical",
    "04_Mechanical\01_Enclosure_CAD",
    "04_Mechanical\02_STEP_Models",
    "04_Mechanical\03_STL_Models",
    "04_Mechanical\04_Assembly_Drawings",
    "04_Mechanical\05_Mechanical_Requirements",
    "05_Firmware",
    "05_Firmware\01_Bootloader",
    "05_Firmware\02_Drivers",
    "05_Firmware\03_Device_Services",
    "05_Firmware\04_Application",
    "05_Firmware\05_Tests",
    "06_Embedded_AI",
    "06_Embedded_AI\01_Datasets",
    "06_Embedded_AI\02_Models",
    "06_Embedded_AI\03_Inference",
    "07_Connectivity",
    "08_Backend_Integration",
    "09_Mobile_Desktop_Applications",
    "10_Manufacturing",
    "10_Manufacturing\01_Gerbers",
    "10_Manufacturing\02_Drill_Files",
    "10_Manufacturing\03_Pick_And_Place",
    "10_Manufacturing\04_Assembly",
    "10_Manufacturing\05_Production_BOM",
    "11_Testing_Validation",
    "11_Testing_Validation\01_Unit_Tests",
    "11_Testing_Validation\02_Integration_Tests",
    "11_Testing_Validation\03_Hardware_Tests",
    "11_Testing_Validation\04_Safety_Tests",
    "12_Regulatory_Quality",
    "13_Datasheets_References",
    "14_Research_Development",
    "15_Release_Archives",
    "16_Design_Change_History"
)

# Shared ecosystem directories.
$SharedFolders = @(
    "00_Shared_Ecosystem",
    "00_Shared_Ecosystem\01_MDP_OS",
    "00_Shared_Ecosystem\02_Common_Electronics",
    "00_Shared_Ecosystem\03_KiCad_Symbol_Libraries",
    "00_Shared_Ecosystem\04_KiCad_Footprint_Libraries",
    "00_Shared_Ecosystem\05_Shared_3D_Models",
    "00_Shared_Ecosystem\06_Common_Firmware_Drivers",
    "00_Shared_Ecosystem\07_Connectivity",
    "00_Shared_Ecosystem\08_AI_Runtime",
    "00_Shared_Ecosystem\09_Backend_Platform",
    "00_Shared_Ecosystem\10_Mobile_Applications",
    "00_Shared_Ecosystem\11_Test_Equipment",
    "00_Shared_Ecosystem\12_Manufacturing_Standards",
    "00_Shared_Ecosystem\13_Regulatory_References",
    "00_Shared_Ecosystem\14_Common_BOM",
    "00_Shared_Ecosystem\15_Engineering_Documentation",
    "00_Project_Management",
    "00_Project_Management\01_Master_Roadmap",
    "00_Project_Management\02_Product_Register",
    "00_Project_Management\03_Procurement",
    "00_Project_Management\04_Manufacturing_Planning",
    "00_Project_Management\05_Risk_Register"
)

New-Item -ItemType Directory -Force -Path $Root | Out-Null

foreach ($Folder in $SharedFolders) {
    New-Item -ItemType Directory -Force `
        -Path (Join-Path $Root $Folder) | Out-Null
}

$Register = [System.Collections.Generic.List[object]]::new()

foreach ($Line in ($Catalogue -split "`r?`n")) {

    $Line = $Line.Trim()

    if ([string]::IsNullOrWhiteSpace($Line)) {
        continue
    }

    $Parts = $Line.Split("|")

    $Division = $Parts[0].Trim()
    $ID = $Parts[1].Trim()
    $Name = $Parts[2].Trim()

    $Slug = ($Name -replace '[^a-zA-Z0-9]+','_').Trim('_')
    $ProductFolder = "${ID}_${Slug}"

    $ProductPath = Join-Path $Root "$Division\$ProductFolder"

    New-Item -ItemType Directory -Force `
        -Path $ProductPath | Out-Null

    foreach ($Subfolder in $Subfolders) {
        New-Item -ItemType Directory -Force `
            -Path (Join-Path $ProductPath $Subfolder) | Out-Null
    }

    # Generate a product README without overwriting existing work.
    $Readme = Join-Path $ProductPath "README.md"

    if (!(Test-Path $Readme)) {
        @"
# $ID - $Name

## Product identity
- Product ID: $ID
- Division: $Division
- Product name: $Name
- Development status: Proposed

## Product purpose
Define the intended use and primary function.

## Target users
Document the intended operators and patient population.

## Electronics
- Main processor:
- Sensors:
- Analog front end:
- Power management:
- Communication interfaces:

## Mechanical design
- Enclosure:
- Dimensions:
- Mounting:
- Connector positions:

## Software
- MDP-OS integration:
- Firmware:
- Connectivity:
- Backend:
- Applications:

## Safety and regulatory
- Hazard analysis:
- Risk controls:
- Applicable standards:
- Verification requirements:

## Engineering checklist
- [ ] Feasibility research
- [ ] Requirements approved
- [ ] System architecture
- [ ] Component selection
- [ ] Datasheets collected
- [ ] Schematic completed
- [ ] Schematic ERC passed
- [ ] PCB completed
- [ ] PCB DRC passed
- [ ] 3D assembly completed
- [ ] Mechanical clearance checked
- [ ] BOM prepared
- [ ] Prototype manufactured
- [ ] Firmware integrated
- [ ] Verification completed
- [ ] Design review completed

## Notes
"@ | Set-Content -Path $Readme -Encoding UTF8
    }

    $Register.Add([PSCustomObject]@{
        Product_ID = $ID
        Product_Name = $Name
        Division = $Division
        Folder = "$Division\$ProductFolder"
        Development_Status = "Proposed"
        Schematic_Status = "Not Started"
        PCB_Status = "Not Started"
        Model_3D_Status = "Not Started"
        Firmware_Status = "Not Started"
        Validation_Status = "Not Started"
    })
}

$Register | Export-Csv `
    -Path (Join-Path $Root "00_Project_Management\02_Product_Register\MDP_78_Product_Register.csv") `
    -NoTypeInformation -Encoding UTF8

# Generate a summary.
$DivisionSummary = $Register |
    Group-Object Division |
    Select-Object @{Name="Division";Expression={$_.Name}},
                  @{Name="Products";Expression={$_.Count}}

$DivisionSummary | Export-Csv `
    -Path (Join-Path $Root "00_Project_Management\02_Product_Register\Division_Summary.csv") `
    -NoTypeInformation -Encoding UTF8

Write-Host ""
Write-Host "============================================" -ForegroundColor Cyan
Write-Host " MDP MEDICAL IoT PRODUCT WORKSPACE CREATED" -ForegroundColor Green
Write-Host "============================================" -ForegroundColor Cyan
Write-Host "Root: $Root"
Write-Host "Products created: $($Register.Count)"
Write-Host "Divisions: $($DivisionSummary.Count)"
Write-Host ""
Write-Host "Product register generated successfully."
Write-Host ""
