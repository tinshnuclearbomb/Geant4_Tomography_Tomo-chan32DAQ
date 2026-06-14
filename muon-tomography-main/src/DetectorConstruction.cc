#include "DetectorConstruction.hh"

#include "DetectorConstructionMessenger.hh"
#include "G4Box.hh"
#include "G4LogicalVolume.hh"
#include "G4MultiFunctionalDetector.hh"
#include "G4NistManager.hh"
#include "G4PSDoseDeposit.hh"
#include "G4PSEnergyDeposit.hh"
#include "G4PVPlacement.hh"
#include "G4PhysicalConstants.hh"
#include "G4RotationMatrix.hh"
#include "G4RunManager.hh"
#include "G4SDManager.hh"
#include "G4SystemOfUnits.hh"
#include "G4Transform3D.hh"
#include "G4Tubs.hh"
#include "G4VPrimitiveScorer.hh"
#include "G4VisAttributes.hh"

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......

DetectorConstruction::DetectorConstruction()
    : G4VUserDetectorConstruction(), targetMaterialStr("G4_Pb"),
      fCheckOverlaps(false) {
  targetX = 6 * cm;
  targetY = 6 * cm;
  targetZ = 12 * cm;
  targetLocationX = 0.0 * cm;
  targetLocationY = 0.0 * cm;
  targetLocationZ = 0.0 * cm;
  fDetConMessenger = new DetectorConstructionMessenger(this);
  // DefineMaterials();
}

DetectorConstruction::~DetectorConstruction() { delete fDetConMessenger; }

G4VPhysicalVolume *DetectorConstruction::Construct() {
  G4NistManager *nist = G4NistManager::Instance();
  G4Material *default_mat = nist->FindOrBuildMaterial("G4_AIR");
  G4Material *targetMaterial = nist->FindOrBuildMaterial(targetMaterialStr);
  G4cout << "\n========================================" << G4endl;
  G4cout << "TARGET MATERIAL: " << targetMaterialStr << G4endl;
  G4cout << "TARGET SIZE: " << targetX/cm << " x " << targetY/cm << " x " << targetZ/cm << " cm" << G4endl;
  G4cout << "========================================\n" << G4endl;
  G4Material *scMaterial =
      nist->FindOrBuildMaterial("G4_PLASTIC_SC_VINYLTOLUENE");

  // ComputeGeometry first
  ComputeGeometry();
  // world volume
  G4Box *solidWorld =
      new G4Box("World", 0.5 * worldSizeX, 0.5 * worldSizeY, 0.5 * worldSizeZ);
  G4LogicalVolume *logicWorld =
      new G4LogicalVolume(solidWorld, default_mat, "World");
  G4VPhysicalVolume *physWorld =
      new G4PVPlacement(0,                // no rotation
                        G4ThreeVector(),  // at (0,0,0)
                        logicWorld,       // its logical volume
                        "World",          // its name
                        0,                // its mother  volume
                        false,            // no boolean operation
                        0,                // copy number
                        fCheckOverlaps);  // overlaps checking

    // ...existing code...

    // target
  G4Box *solidTarget =
      new G4Box("target", targetX / 2, targetY / 2, targetZ / 2);
  G4LogicalVolume *logTarget =
      new G4LogicalVolume(solidTarget, targetMaterial, "target");
  new G4PVPlacement(
      0, G4ThreeVector(targetLocationX, targetLocationY, targetLocationZ),
      logTarget, "target", logicWorld, false, 0, fCheckOverlaps);

  // scintillators - BOT layer (standard: 2.5 cm pixel, 1.3 cm thick)
  G4Box *solidScX =
      new G4Box("solidScX", 0.5 * scSizeX, 0.5 * scSizeY, 0.5 * scSizeZ);
  G4LogicalVolume *logicScX =
      new G4LogicalVolume(solidScX, scMaterial, "logicScX");

  G4Box *solidScY =
      new G4Box("solidScY", 0.5 * scSizeY, 0.5 * scSizeX, 0.5 * scSizeZ);
  G4LogicalVolume *logicScY =
      new G4LogicalVolume(solidScY, scMaterial, "logicScY");

  // scintillators - TOP layer (1.3 cm pixel, 2.5 cm thick)
  G4double scSizeX_top = 1.3 * cm;
  G4double scSizeZ_top = 2.5 * cm;
  G4Box *solidScX_top =
      new G4Box("solidScX_top", 0.5 * scSizeX_top, 0.5 * scSizeY, 0.5 * scSizeZ_top);
  G4LogicalVolume *logicScX_top =
      new G4LogicalVolume(solidScX_top, scMaterial, "logicScX_top");

  G4Box *solidScY_top =
      new G4Box("solidScY_top", 0.5 * scSizeY, 0.5 * scSizeX_top, 0.5 * scSizeZ_top);
  G4LogicalVolume *logicScY_top =
      new G4LogicalVolume(solidScY_top, scMaterial, "logicScY_top");

  G4int copyNoX = 0;  // X bars: BOT X1(0-5), BOT X2(6-11), TOP X1(12-15), TOP X2(16-19)
  G4int copyNoY = 20;  // Y bars: BOT Y(20-25), TOP Y(26-29)

  // Đặt vị trí Z cho 2 layer
  G4double layerDistanceTop = 10 * cm; // TOP cách tâm 10 cm
  G4double layerDistanceBot = 55 * cm; // BOT cách tâm 55 cm (mặt dưới target → X1 = 50 cm)
  G4double layerZPosition[2] = { -layerDistanceBot, layerDistanceTop};

  // Panel gap cho mỗi layer
  // TOP: X1↔Y↔X2, gap 10 cm → X1↔X2 tâm-tâm = 20 cm, θ_max ≈ 3.7°
    G4double panelGap_top = 10.0 * cm;
    G4double panelGap[2] = { 1.3 * cm, panelGap_top };   // [BOT, TOP]

  // Số bar mỗi layer: BOT=6, TOP=4
  int nBar_layer[2] = { 6, 4 };  // [BOT, TOP]

  // place solid Scintillator
  // BOT: X1(6) + X2(6) + Y(6) = 18 bars
  // TOP: X1(4) + X2(4) + Y(4) = 12 bars
  // Total: 30 bars = 30 channels
  for (int iLayer = 0; iLayer < nLayerTop + nLayerBottom; iLayer++) {
    bool isTop = (iLayer == 1);
    int nB = nBar_layer[iLayer];
    double baseZ = layerZPosition[iLayer];
    double pGap = panelGap[iLayer];
    G4LogicalVolume* lv_X = isTop ? logicScX_top : logicScX;
    G4LogicalVolume* lv_Y = isTop ? logicScY_top : logicScY;
    double barW = isTop ? scSizeX_top : scSizeX;  // 1.3 or 2.5 cm
    double barPitch = barW + scGapX;
    double totalW = nB * barPitch;

    // Tấm X thứ nhất (X1)
    for (int iBar = 0; iBar < nB; iBar++) {
      double off = iBar * barPitch - totalW / 2 + barW / 2;
      new G4PVPlacement(0, G4ThreeVector(off, 0, baseZ), lv_X, "ScX", logicWorld, false, copyNoX, fCheckOverlaps);
      G4cout << "copyNo=" << copyNoX << " layer=" << iLayer << " plane=X1 bar=" << iBar << G4endl;
      copyNoX++;
    }
    // Tấm X thứ hai (X2) — cả BOT và TOP đều có
    for (int iBar = 0; iBar < nB; iBar++) {
      double off = iBar * barPitch - totalW / 2 + barW / 2;
      new G4PVPlacement(0, G4ThreeVector(off, 0, baseZ + 2 * pGap), lv_X, "ScX", logicWorld, false, copyNoX, fCheckOverlaps);
      G4cout << "copyNo=" << copyNoX << " layer=" << iLayer << " plane=X2 bar=" << iBar << G4endl;
      copyNoX++;
    }
    // Tấm Y (giữa X1 và X2)
    for (int iBar = 0; iBar < nB; iBar++) {
      double off = iBar * barPitch - totalW / 2 + barW / 2;
      new G4PVPlacement(0, G4ThreeVector(0, off, baseZ + pGap), lv_Y, "ScY", logicWorld, false, copyNoY, fCheckOverlaps);
      G4cout << "copyNo=" << copyNoY << " layer=" << iLayer << " plane=Y bar=" << iBar << G4endl;
      copyNoY++;
    }
  }

  //------------------------------------------------
  // Visualization attributes
  //------------------------------------------------

  logicWorld->SetVisAttributes(G4VisAttributes::GetInvisible());
  logicScX->SetVisAttributes(new G4VisAttributes(G4Colour(.0, 1.0, 1., 1.0)));
  logicScY->SetVisAttributes(new G4VisAttributes(G4Colour(0.0, 0.0, 1., 0.4)));
  logicScX_top->SetVisAttributes(new G4VisAttributes(G4Colour(1.0, 1.0, 0., 1.0)));  // yellow
  logicScY_top->SetVisAttributes(new G4VisAttributes(G4Colour(1.0, 0.5, 0., 0.4)));  // orange
  logTarget->SetVisAttributes(new G4VisAttributes(G4Colour(.3, 1., .3, 1.0)));

  // always return the physical World
  //
  return physWorld;
}

void DetectorConstruction::ConstructSDandField() {
  G4SDManager::GetSDMpointer()->SetVerboseLevel(0);

  // ...existing code...

  G4MultiFunctionalDetector *mfDetX = new G4MultiFunctionalDetector("detX");
  G4SDManager::GetSDMpointer()->AddNewDetector(mfDetX);
  G4VPrimitiveScorer *primitiv1 = new G4PSEnergyDeposit("edep");
  mfDetX->RegisterPrimitive(primitiv1);
  SetSensitiveDetector("logicScX", mfDetX);
  SetSensitiveDetector("logicScX_top", mfDetX);  // TOP X bars → same SD

  G4MultiFunctionalDetector *mfDetY = new G4MultiFunctionalDetector("detY");
  G4SDManager::GetSDMpointer()->AddNewDetector(mfDetY);
  G4VPrimitiveScorer *primitiv2 = new G4PSEnergyDeposit("edep");
  mfDetY->RegisterPrimitive(primitiv2);
  SetSensitiveDetector("logicScY", mfDetY);
  SetSensitiveDetector("logicScY_top", mfDetY);  // TOP Y bars → same SD
}

void DetectorConstruction::ComputeGeometry() {
  scSizeX = 2.5 * cm;
  scSizeY = 25.0 * cm;
  scSizeZ = 1.3 * cm;
  scGapX = 0.01 * cm;  // 0.1 mm
  scGapZ = 0.2 * cm;
  nScBar = 5;
  nLayerTop = 1;
  nLayerBottom = 1;

  layerGapZ = 1 * cm;
  topBotGap = 50 * cm;

  layerSizeX = 6 * scSizeX + 6 * scGapX;  // BOT layer coverage: 6 bars
  layerSizeY = 6 * scSizeX + 6 * scGapX;
  layerSizeZ = scSizeZ + scGapZ;

  concreteX = 13 * cm;
  concreteY = 13 * cm;
  concreteZ = 13 * cm;

  // World phải chứa: BOT X1 ở z=-55, BOT X2 ở z=-45, TOP X1 ở z=+10, TOP X2 ở z=+15
  // Span: -55 đến +15 = 70 cm, thêm margin
  worldSizeX = 2.0 * layerSizeX;
  worldSizeY = 2.0 * layerSizeY;
  worldSizeZ = 160 * cm;  // ±80 cm, đủ cho tất cả panels
}
