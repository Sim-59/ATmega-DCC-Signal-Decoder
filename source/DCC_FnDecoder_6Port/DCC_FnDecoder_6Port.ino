//  Ergänzungen - basierend auf unten veröffentlichtem Sketch                           MiHo 2026-12-10
//  https://simandit.de/simwiki/doku.php?id=modellbahn:umbauten:dcc-dekoder
//  ACK-Rückmeldung für CV-Lesen am Programmiergleis (PT) mit Zusatz-Schaltung an AUX2 möglich
//	zuschaltbare zusätzliche Last von 60mA (z.B. Lastwiderstand) notwendig
//  Die Funktionstasten steuern die Ausgänge LV, LR, AUX1 ... AUX4
//  F0 schaltet richtungsabhängig LV und LR z.B. Schlusslichter (Richtung konfigurierbar mit CV29) 
//  Funktionsmapping von LR auf F1 ... F4
//  Funktionsmapping vom AUX1 ... AUX4 auf F0 ... F12
//  Ausgänge LV, LR, AUX1 ... AUX4 können gedimmt werden
//
//  CV1 = Dekoder-Adresse, default 3
//  CV8 -> Schreiben erzeugt Dekoder-Reset
//  CV17/CV18 lange Dekoderadresse, kann mit CV29-Bit5 = 1 (64) aktiviert werden
//  CV29 = Configurations-Byte, default 2, 
//    Bit0 = 1 (1) dreht die Fahrtrichtung um
//    Bit5 = 1 (64) aktiviert erweiterte Adressierung mit CV17/CV18
//  CV33 ... CV46 Funktionsmapping für LR, AUX1, AUX2
//      CV33 default 1,  F0-Vorwärts steuert LV bzw. LF, z.B. Schlusslicht Vorwärtsfahrt
//      CV34 default 2,  F0-Rückwärts steuert LR, z.B. Schlusslicht Rückwärtsfahrt
//      CV35 default 4,  F1 steuert AUX1, z.B. Innenbeleuchtung
//      CV36 default 8,  F2 steuert AUX2
//      CV37 default 16, F3 steuert AUX3
//      CV38 default 4,  F4 steuert AUX4
//  CV49, CV50 für Steuerung von LV, LR
//      Bit7=1 immer an
//      Bit6=1 aus, wenn vorwärts
//      Bit5=1 aus, wenn rückwärts
//  CV51 ...CV56 Dimmwert für LV, LR, AUX1 ... AUX4 default 15
//      Bit0 ... Bit4  (0 ... 31) 1=dunkel bis 31=volle Helligkeit, 0 wird auf 1 gesetzt
//  CV64 Sub-Versionsnummer
//
//  Erst-Initialisierung bei unprogrammiertem EEPROM
//  --------------------------------------------------------------------------------------------
//
//  Ausgangs-Idee - Arduino Digispark ATtiny85                                  JoFri 2024-08-12
//  https://jo-fri.github.io/Eisenbahn/DCC_ATtiny85/
//
//  benötigt wird die NmraDcc-master.zip  <NmraDcc.h> 
//  Diese Bibliothek ist auf neuerem Stand unter:  https://github.com/mrrwa/NmraDcc
//  hier gibst auch ältere Versionen https://reference.arduino.cc/reference/en/libraries/nmradcc/  
//  es wird die <NmraDcc.h> in der Version 2.0.17 benötigt.
//
//  Weitere Quelle:
//  Production 17 Function DCC Decoder   Dec_17LED_1Ftn.ino
//  Version 6.01  Geoff Bunza 2014,2015,2016,2017,2018
//

#include <NmraDcc.h>

//define the destination board
//#define UNO

#define MAN_VERSION       80    // used in init call, is read in CV#7
#define SUB_VERSION       10

#ifdef UNO
  #define DCC_PIN         2     // DCC-Signal
  #define DCC_ACK_PIN     12    // ACK for CV reading
  #define LV_PIN          3     // LV
  #define LR_PIN          5     // LR
  #define LCAB_PIN        6     // AUX1
  #define AUX2_PIN        9     // AUX2
  #define AUX3_PIN        10    // AUX3
  #define AUX4_PIN        11    // AUX4
  #define DEBUG

#else
  #define DCC_PIN         2     // DCC signal
  #define DCC_ACK_PIN     9     // 60 mA-circuit can be temporarily connected to pin 4 for CV reading
  #define LV_PIN          3     // ws - LV
  #define LR_PIN          5     // ge - LR
  #define LCAB_PIN        6     // gn - AUX1
  #define AUX2_PIN        9     // vi - AUX2 (optional ACK for CV reading with Jumper)
  #define AUX3_PIN        10    // AUX3
  #define AUX4_PIN        11    // AUX4
#endif

// NMRA s-9.2.2_2012_10
// FL (f) in CV #33, FL (r) in CV#34, F1 in CV #35 ...
// CVs 33-37 control outputs 1-8
// CVs 38-42 control outputs 4-11
// CVs 43-46 control outputs 7-14
//
// Beispiel Kuehn-125 (6 outputs)
// CVs 33-37, Bit0 (1), Bit1 (2), Bit2 (4), Bit3 (8), Bit4 (16), Bit5 (32)      steuern Ausgänge 1-6 mit F0V, F0R, F1-F3
// CVs 38-42, Bit5 (32), Bit6 (64), Bit7 (128), Bit0 (1), Bit1 (2), Bit2 (4)    steuern Ausgänge 1-6 mit F4-F8
// CVs 43-46, Bit2 (4), Bit3 (8), Bit4 (16), Bit5 (32), Bit6 (64), Bit7 (128)   steuern Ausgänge 1-6 mit F9-F12
//
// CVs 49, 50 für Lichteffekte Ausgänge LV, LR: 
//    Bit7 (128) Funktion schaltet immer
//    Bit6 (64) aus, wenn vorwärts
//    Bit5 (32) aus, wenn rückwärts

#define CV_LV_MODE   49   // Effekte LV (Licht Vorwärtsfahrt)
#define CV_LR_MODE   50   // Effekte LR (Licht Rückwärtsfahrt)
#define CV_LV_DIM    51   // Dimmwert LV (Licht Vorwärtsfahrt)
#define CV_LR_DIM    52   // Dimmwert LR (Licht Rückwärtsfahrt)
#define CV_AUX1_DIM  53   // Dimmwert AUX1 (Innenbeleuchtung)
#define CV_AUX2_DIM  54   // Dimmwert AUX2
#define CV_AUX3_DIM  55   // Dimmwert AUX3
#define CV_AUX4_DIM  56   // Dimmwert AUX4

#define CV_F0_F_MAP  33
#define CV_F0_R_MAP  34
#define CV_F1_MAP    35
#define CV_F2_MAP    36
#define CV_F3_MAP    37
#define CV_F4_MAP    38
#define CV_F5_MAP    39
#define CV_F6_MAP    40
#define CV_F7_MAP    41
#define CV_F8_MAP    42
#define CV_F9_MAP    43
#define CV_F10_MAP   44
#define CV_F11_MAP   45
#define CV_F12_MAP   46

#define CV_SUB_VERSION    64

#define F0_F_MAP_DEFAULT 1
#define F0_R_MAP_DEFAULT 2
#define F1_MAP_DEFAULT   4
#define F2_MAP_DEFAULT   8
#define F3_MAP_DEFAULT   16
#define F4_MAP_DEFAULT   4

boolean richtung = false;        // Fahrtrichtungsauswertung
uint8_t cv29_byte, cv_lv_cfg, cv_lr_cfg;
uint8_t cv33_f0f_map, cv34_f0r_map, cv35_f1map, cv36_f2map, cv37_f3map, cv38_f4map, cv39_f5map, cv40_f6map;
uint8_t cv41_f7map, cv42_f8map, cv43_f9map, cv44_f10map, cv45_f11map, cv46_f12map;
uint8_t cv_lv_dim, cv_lr_dim, cv_aux1_dim, cv_aux2_dim, cv_aux3_dim, cv_aux4_dim;

// Exponentielles Feld Basis  f(x)=255*(x/31​)^2
uint8_t dimArray[32] = {0,0,1,2,4,7,10,13,17,21,27,32,38,45,52,60,68,77,86,96,106,117,128,140,153,166,179,193,208,223,239,255};

NmraDcc Dcc;
DCC_MSG Packet;

struct CVPair {
  uint16_t CV;
  uint8_t Value;
};

CVPair FactoryDefaultCVs[] = {

	// The CV Below defines the Short DCC Address
  {CV_MULTIFUNCTION_PRIMARY_ADDRESS, DEFAULT_MULTIFUNCTION_DECODER_ADDRESS},

  // These two CVs define the Long DCC Address
  {CV_MULTIFUNCTION_EXTENDED_ADDRESS_MSB, CALC_MULTIFUNCTION_EXTENDED_ADDRESS_MSB(DEFAULT_MULTIFUNCTION_DECODER_ADDRESS)},
  {CV_MULTIFUNCTION_EXTENDED_ADDRESS_LSB, CALC_MULTIFUNCTION_EXTENDED_ADDRESS_LSB(DEFAULT_MULTIFUNCTION_DECODER_ADDRESS)},
  {CV_F0_F_MAP, F0_F_MAP_DEFAULT},
  {CV_F0_R_MAP, F0_R_MAP_DEFAULT},
  {CV_F1_MAP, F1_MAP_DEFAULT},
  {CV_F2_MAP, F2_MAP_DEFAULT},
  {CV_F3_MAP, F3_MAP_DEFAULT},
  {CV_F4_MAP, F4_MAP_DEFAULT},
  {CV_F5_MAP, 0},
  {CV_F6_MAP, 0},
  {CV_F7_MAP, 0},
  {CV_F8_MAP, 0},
  {CV_F9_MAP, 0},
  {CV_F10_MAP, 0},
  {CV_F11_MAP, 0},
  {CV_F12_MAP, 0},
  {CV_LV_MODE, 0},
  {CV_LR_MODE, 0},
  {CV_LV_DIM, 22},
  {CV_LR_DIM, 22},
  {CV_AUX1_DIM, 22},
  {CV_AUX2_DIM, 22},
  {CV_AUX3_DIM, 22},
  {CV_AUX4_DIM, 22},
  {CV_SUB_VERSION,SUB_VERSION},

// ONLY uncomment 1 CV_29_CONFIG line below as approprate
//  {CV_29_CONFIG,                                      0},   // Short Address 14 Speed Steps
  {CV_29_CONFIG,                       CV29_F0_LOCATION},     // Short Address 28/128 Speed Steps
//  {CV_29_CONFIG, CV29_EXT_ADDRESSING | CV29_F0_LOCATION},   // Long  Address 28/128 Speed Steps  
};

// uint8_t FactoryDefaultCVIndex = sizeof(FactoryDefaultCVs) / sizeof(CVPair);
// auf 0 setzen, damit keine Reset-Initialisierung in der Loop erfolgt
uint8_t FactoryDefaultCVIndex = 0;

void notifyCVResetFactoryDefault() {
  // Make FactoryDefaultCVIndex non-zero and equal to num CV's to be reset
  // to flag to the loop() function that a reset to Factory Defaults needs to be done
  FactoryDefaultCVIndex = sizeof(FactoryDefaultCVs) / sizeof(CVPair);
};

void setup() {

  #if defined DEBUG  
    Serial.begin(115200);
    Serial.println("DCC Function Decoder");
    Serial.println();
  #endif

// initialize the digital pins as an outputs
  pinMode(DCC_ACK_PIN, OUTPUT );    // ACK-SIgnal
  digitalWrite(DCC_ACK_PIN, LOW);
  pinMode(LV_PIN, OUTPUT);
  digitalWrite(LV_PIN, LOW); 
  pinMode(LCAB_PIN, OUTPUT);
  digitalWrite(LCAB_PIN, LOW); 
  pinMode(LR_PIN, OUTPUT);    
  digitalWrite(LR_PIN, LOW); 

  pinMode(DCC_PIN, INPUT);          // DCC Eingang
 
  if ((Dcc.getCV(CV_MULTIFUNCTION_PRIMARY_ADDRESS) == 255) || (Dcc.getCV(CV_MULTIFUNCTION_PRIMARY_ADDRESS) == 0)){
    FactoryDefaultCVIndex = sizeof(FactoryDefaultCVs) / sizeof(CVPair);
  }
  cv29_byte = Dcc.getCV(CV_29_CONFIG);

  cv_lv_cfg = Dcc.getCV(CV_LV_MODE);
  cv_lr_cfg = Dcc.getCV(CV_LR_MODE);

  cv33_f0f_map = Dcc.getCV(CV_F0_F_MAP);
  cv34_f0r_map = Dcc.getCV(CV_F0_R_MAP);
  cv35_f1map = Dcc.getCV(CV_F1_MAP);
  cv36_f2map = Dcc.getCV(CV_F2_MAP);
  cv37_f3map = Dcc.getCV(CV_F3_MAP);
  cv38_f4map = Dcc.getCV(CV_F4_MAP);
  cv39_f5map = Dcc.getCV(CV_F5_MAP);
  cv40_f6map = Dcc.getCV(CV_F6_MAP);
  cv41_f7map = Dcc.getCV(CV_F7_MAP);
  cv42_f8map = Dcc.getCV(CV_F8_MAP);
  cv43_f9map = Dcc.getCV(CV_F9_MAP);
  cv44_f10map = Dcc.getCV(CV_F10_MAP);
  cv45_f11map = Dcc.getCV(CV_F11_MAP);
  cv46_f12map = Dcc.getCV(CV_F12_MAP);

  cv_lv_dim = Dcc.getCV(CV_LV_DIM);
  if (cv_lv_dim < 1) cv_lv_dim = 1;
  if (cv_lv_dim > 31) cv_lv_dim = 31;
//  cv_lv_dim = cv_lv_dim << 3;

  cv_lr_dim = Dcc.getCV(CV_LR_DIM);
  if (cv_lr_dim < 1) cv_lr_dim = 1;
  if (cv_lr_dim > 31) cv_lr_dim = 31;
//  cv_lr_dim = cv_lr_dim << 3;

  cv_aux1_dim = Dcc.getCV(CV_AUX1_DIM);
  if (cv_aux1_dim < 1) cv_aux1_dim = 1;
  if (cv_aux1_dim > 31) cv_aux1_dim = 31;
//  cv_aux1_dim = cv_aux1_dim << 3;
 
  cv_aux2_dim = Dcc.getCV(CV_AUX2_DIM);
  if (cv_aux2_dim < 1) cv_aux2_dim = 1;
  if (cv_aux2_dim > 31) cv_aux2_dim = 31;
 
  cv_aux3_dim = Dcc.getCV(CV_AUX3_DIM);
  if (cv_aux3_dim < 1) cv_aux3_dim = 1;
  if (cv_aux3_dim > 31) cv_aux3_dim = 31;
 
  cv_aux4_dim = Dcc.getCV(CV_AUX4_DIM);
  if (cv_aux4_dim < 1) cv_aux4_dim = 1;
  if (cv_aux4_dim > 31) cv_aux4_dim = 31;

  // Setup which External Interrupt, the Pin it's associated with that we're using and enable the Pull-Up
  Dcc.pin(0, DCC_PIN, 0);
  // Call the main DCC Init function to enable the DCC Receiver
  Dcc.init(MAN_ID_DIY, MAN_VERSION, FLAGS_MY_ADDRESS_ONLY, 0);  // mit FLAGS... werden nur eigene Adressen angenommen
  
  #if defined DEBUG  
    Serial.println("Decoder initialized");
  #endif
}

void loop() {
  // You MUST call the NmraDcc.process() method frequently from the Arduino loop() function for correct library operation
  Dcc.process();
  
  if (FactoryDefaultCVIndex && Dcc.isSetCVReady()) {
    FactoryDefaultCVIndex--;  // Decrement first as initially it is the size of the array
    Dcc.setCV(FactoryDefaultCVs[FactoryDefaultCVIndex].CV, FactoryDefaultCVs[FactoryDefaultCVIndex].Value);
    #if defined DEBUG  
      Serial.println("RESET");
    #endif
  }
}
// This function is called by the NmraDcc library when a DCC ACK needs to be sent
// Calling this function should cause an increased 60ma current drain on the power supply for 6ms to ACK a CV Read 
void notifyCVAck(void)
{
  digitalWrite( DCC_ACK_PIN, HIGH );
  delay( 8 );  
  digitalWrite( DCC_ACK_PIN, LOW );
  #if defined DEBUG  
    Serial.println("ACK");
  #endif
}

// Richtungserkennung
void notifyDccSpeed(uint16_t Addr, DCC_ADDR_TYPE AddrType, uint8_t speed, DCC_DIRECTION dir, DCC_SPEED_STEPS speedSteps) {
    richtung = dir; 
    if ((cv29_byte & 0x01) != 0) richtung = !richtung;                              // CV29-Bit0 = 1 invertiert die Richtungserkennung
}

// Funktionstasten
void notifyDccFunc(uint16_t Addr, DCC_ADDR_TYPE AddrType, FN_GROUP FuncGrp, uint8_t FuncState) {
    switch (FuncGrp) {
      case FN_0_4:
        if ((cv_lv_cfg & 0x80) == 0) {                                                                               // CV49-Bit7 = 1 schaltet für PB0 die Richtungserkennung aus
          if ((((cv29_byte & 0x01) == 0) && ((cv_lv_cfg & 0x40) == 0)) || (((cv29_byte & 0x01) == 1) && ((cv_lv_cfg & 0x20) == 0))) {   // Bei Richtungs-Invertierung auch die Richtungs-Bits in CV49 wechseln
           analogWrite(LV_PIN, (richtung && ((FuncState & FN_BIT_00) >> 4)) * dimArray[cv_lv_dim]);                             // LV bei F0 in Fahrrichtung vorwärts, wenn nicht deaktiviert in CV49
          }
        } else {
          analogWrite(LV_PIN, ((FuncState & FN_BIT_00) >> 4) * dimArray[cv_lv_dim]);                                           // LV bei F0 in beiden Fahrtrichtungen
        }
        if ((cv_lr_cfg & 0x80) == 0) {                                                                // CV50-Bit7 = 1 schaltet für LR die Richtungserkennung aus
          if ((((cv29_byte & 0x01) == 0) && ((cv_lr_cfg & 0x20) == 0)) || (((cv29_byte & 0x01) == 1) && ((cv_lr_cfg & 0x40) == 0))) {   // Bei Richtungs-Invertierung auch die Richtungs-Bits in CV50 wechseln
            if (cv33_f0f_map & 0x02) analogWrite(LR_PIN, (!richtung && ((FuncState & FN_BIT_00) >> 4)) * dimArray[cv_lr_dim]);   // LR bei F0-F in Fahrrichtung rückwärts, wenn nicht deaktiviert in CV50
            if (cv34_f0r_map & 0x02) analogWrite(LR_PIN, (!richtung && ((FuncState & FN_BIT_00) >> 4)) * dimArray[cv_lr_dim]);   // LR bei F0-R in Fahrrichtung rückwärts, wenn nicht deaktiviert in CV50
            if (cv35_f1map & 0x02) analogWrite(LR_PIN, (!richtung && (FuncState & FN_BIT_01)) * dimArray[cv_lr_dim]);            // LR bei F1 in Fahrrichtung rückwärts, wenn nicht deaktiviert in CV50
            if (cv36_f2map & 0x02) analogWrite(LR_PIN, (!richtung && ((FuncState & FN_BIT_02) >> 1)) * dimArray[cv_lr_dim]);     // LR bei F2 in Fahrrichtung rückwärts, wenn nicht deaktiviert in CV50
            if (cv37_f3map & 0x02) analogWrite(LR_PIN, (!richtung && ((FuncState & FN_BIT_03) >> 2)) * dimArray[cv_lr_dim]);     // LR bei F3 in Fahrrichtung rückwärts, wenn nicht deaktiviert in CV50
            if (cv38_f4map & 0x40) analogWrite(LR_PIN, (!richtung && ((FuncState & FN_BIT_04) >> 3)) * dimArray[cv_lr_dim]);     // LR bei F4 in Fahrrichtung rückwärts, wenn nicht deaktiviert in CV50
          }
        } else {
          if (cv33_f0f_map & 0x02) analogWrite(LR_PIN, ((FuncState & FN_BIT_00) >> 4) * dimArray[cv_lr_dim]);   // LR bei F0-F in beiden Fahrtrichtungen
          if (cv34_f0r_map & 0x02) analogWrite(LR_PIN, ((FuncState & FN_BIT_00) >> 4) * dimArray[cv_lr_dim]);   // LR bei F0-R in beiden Fahrtrichtungen
          if (cv35_f1map & 0x02) analogWrite(LR_PIN, ((FuncState & FN_BIT_01)) * dimArray[cv_lr_dim]);          // LR bei F1 in beiden Fahrtrichtungen
          if (cv36_f2map & 0x02) analogWrite(LR_PIN, ((FuncState & FN_BIT_02) >> 1) * dimArray[cv_lr_dim]);     // LR bei F2 in beiden Fahrtrichtungen
          if (cv37_f3map & 0x02) analogWrite(LR_PIN, ((FuncState & FN_BIT_03) >> 2) * dimArray[cv_lr_dim]);     // LR bei F3 in beiden Fahrtrichtungen
          if (cv38_f4map & 0x40) analogWrite(LR_PIN, ((FuncState & FN_BIT_04) >> 3) * dimArray[cv_lr_dim]);     // LR bei F4 in beiden Fahrtrichtungen
        }

        if (cv33_f0f_map & 0x04) analogWrite(LCAB_PIN, ((FuncState & FN_BIT_00) >> 4) * dimArray[cv_aux1_dim]);  // AUX1 bei F0-F
        if (cv34_f0r_map & 0x04) analogWrite(LCAB_PIN, ((FuncState & FN_BIT_00) >> 4) * dimArray[cv_aux1_dim]);  // AUX1 bei F0-R
        if (cv35_f1map & 0x04) analogWrite(LCAB_PIN, (FuncState & FN_BIT_01) * dimArray[cv_aux1_dim]);           // AUX1 bei F1
        if (cv36_f2map & 0x04) analogWrite(LCAB_PIN, ((FuncState & FN_BIT_02) >> 1) * dimArray[cv_aux1_dim]);    // AUX1 bei F2
        if (cv37_f3map & 0x04) analogWrite(LCAB_PIN, ((FuncState & FN_BIT_03) >> 2) * dimArray[cv_aux1_dim]);    // AUX1 bei F3
        if (cv38_f4map & 0x80) analogWrite(LCAB_PIN, ((FuncState & FN_BIT_04) >> 3) * dimArray[cv_aux1_dim]);    // AUX1 bei F4

        if (cv33_f0f_map & 0x08) analogWrite(AUX2_PIN, ((FuncState & FN_BIT_00) >> 4) * dimArray[cv_aux2_dim]);   // AUX2 bei F0-F
        if (cv34_f0r_map & 0x08) analogWrite(AUX2_PIN, ((FuncState & FN_BIT_00) >> 4) * dimArray[cv_aux2_dim]);   // AUX2 bei F0-R
        if (cv35_f1map & 0x08) analogWrite(AUX2_PIN, (FuncState & FN_BIT_01) * dimArray[cv_aux2_dim]);            // AUX2 bei F1
        if (cv36_f2map & 0x08) analogWrite(AUX2_PIN, ((FuncState & FN_BIT_02) >> 1) * dimArray[cv_aux2_dim]);     // AUX2 bei F2
        if (cv37_f3map & 0x08) analogWrite(AUX2_PIN, ((FuncState & FN_BIT_03) >> 2) * dimArray[cv_aux2_dim]);     // AUX2 bei F3
        if (cv38_f4map & 0x01) analogWrite(AUX2_PIN, ((FuncState & FN_BIT_04) >> 3) * dimArray[cv_aux2_dim]);     // AUX2 bei F4

        if (cv33_f0f_map & 0x10) analogWrite(AUX3_PIN, ((FuncState & FN_BIT_00) >> 4) * dimArray[cv_aux3_dim]);   // AUX3 bei F0-F
        if (cv34_f0r_map & 0x10) analogWrite(AUX3_PIN, ((FuncState & FN_BIT_00) >> 4) * dimArray[cv_aux3_dim]);   // AUX3 bei F0-R
        if (cv35_f1map & 0x10) analogWrite(AUX3_PIN, (FuncState & FN_BIT_01) * dimArray[cv_aux3_dim]);            // AUX3 bei F1
        if (cv36_f2map & 0x10) analogWrite(AUX3_PIN, ((FuncState & FN_BIT_02) >> 1) * dimArray[cv_aux3_dim]);     // AUX3 bei F2
        if (cv37_f3map & 0x10) analogWrite(AUX3_PIN, ((FuncState & FN_BIT_03) >> 2) * dimArray[cv_aux3_dim]);     // AUX3 bei F3
        if (cv38_f4map & 0x02) analogWrite(AUX3_PIN, ((FuncState & FN_BIT_04) >> 3) * dimArray[cv_aux3_dim]);     // AUX3 bei F4

        if (cv33_f0f_map & 0x20) analogWrite(AUX4_PIN, ((FuncState & FN_BIT_00) >> 4) * dimArray[cv_aux4_dim]);   // AUX4 bei F0-F
        if (cv34_f0r_map & 0x20) analogWrite(AUX4_PIN, ((FuncState & FN_BIT_00) >> 4) * dimArray[cv_aux4_dim]);   // AUX4 bei F0-R
        if (cv35_f1map & 0x20) analogWrite(AUX4_PIN, (FuncState & FN_BIT_01) * dimArray[cv_aux4_dim]);            // AUX4 bei F1
        if (cv36_f2map & 0x20) analogWrite(AUX4_PIN, ((FuncState & FN_BIT_02) >> 1) * dimArray[cv_aux4_dim]);     // AUX4 bei F2
        if (cv37_f3map & 0x20) analogWrite(AUX4_PIN, ((FuncState & FN_BIT_03) >> 2) * dimArray[cv_aux4_dim]);     // AUX4 bei F3
        if (cv38_f4map & 0x04) analogWrite(AUX4_PIN, ((FuncState & FN_BIT_04) >> 3) * dimArray[cv_aux4_dim]);     // AUX4 bei F4
        break;

      case FN_5_8:
        if (cv39_f5map & 0x80) analogWrite(LCAB_PIN, (FuncState & FN_BIT_05) * dimArray[cv_aux1_dim]);           // AUX1 bei F5
        if (cv40_f6map & 0x80) analogWrite(LCAB_PIN, ((FuncState & FN_BIT_06) >> 1) * dimArray[cv_aux1_dim]);    // AUX1 bei F6
        if (cv41_f7map & 0x80) analogWrite(LCAB_PIN, ((FuncState & FN_BIT_07) >> 2) * dimArray[cv_aux1_dim]);    // AUX1 bei F7
        if (cv42_f8map & 0x80) analogWrite(LCAB_PIN, ((FuncState & FN_BIT_08) >> 3) * dimArray[cv_aux1_dim]);    // AUX1 bei F8

        if (cv39_f5map & 0x01) analogWrite(AUX2_PIN, (FuncState & FN_BIT_05) * dimArray[cv_aux2_dim]);           // AUX2 bei F5
        if (cv40_f6map & 0x01) analogWrite(AUX2_PIN, ((FuncState & FN_BIT_06) >> 1) * dimArray[cv_aux2_dim]);    // AUX2 bei F6
        if (cv41_f7map & 0x01) analogWrite(AUX2_PIN, ((FuncState & FN_BIT_07) >> 2) * dimArray[cv_aux2_dim]);    // AUX2 bei F7
        if (cv42_f8map & 0x01) analogWrite(AUX2_PIN, ((FuncState & FN_BIT_08) >> 3) * dimArray[cv_aux2_dim]);    // AUX2 bei F8

        if (cv39_f5map & 0x02) analogWrite(AUX3_PIN, (FuncState & FN_BIT_05) * dimArray[cv_aux3_dim]);           // AUX3 bei F5
        if (cv40_f6map & 0x02) analogWrite(AUX3_PIN, ((FuncState & FN_BIT_06) >> 1) * dimArray[cv_aux3_dim]);    // AUX3 bei F6
        if (cv41_f7map & 0x02) analogWrite(AUX3_PIN, ((FuncState & FN_BIT_07) >> 2) * dimArray[cv_aux3_dim]);    // AUX3 bei F7
        if (cv42_f8map & 0x02) analogWrite(AUX3_PIN, ((FuncState & FN_BIT_08) >> 3) * dimArray[cv_aux3_dim]);    // AUX3 bei F8

        if (cv39_f5map & 0x04) analogWrite(AUX3_PIN, (FuncState & FN_BIT_05) * dimArray[cv_aux4_dim]);           // AUX4 bei F5
        if (cv40_f6map & 0x04) analogWrite(AUX3_PIN, ((FuncState & FN_BIT_06) >> 1) * dimArray[cv_aux4_dim]);    // AUX4 bei F6
        if (cv41_f7map & 0x04) analogWrite(AUX3_PIN, ((FuncState & FN_BIT_07) >> 2) * dimArray[cv_aux4_dim]);    // AUX4 bei F7
        if (cv42_f8map & 0x04) analogWrite(AUX3_PIN, ((FuncState & FN_BIT_08) >> 3) * dimArray[cv_aux4_dim]);    // AUX4 bei F8
        break;

      case FN_9_12:
        if (cv43_f9map & 0x10) analogWrite(LCAB_PIN, (FuncState & FN_BIT_09) * dimArray[cv_aux1_dim]);           // AUX1 bei F9
        if (cv44_f10map & 0x10) analogWrite(LCAB_PIN, ((FuncState & FN_BIT_10) >> 1) * dimArray[cv_aux1_dim]);   // AUX1 bei F10
        if (cv45_f11map & 0x10) analogWrite(LCAB_PIN, ((FuncState & FN_BIT_11) >> 2) * dimArray[cv_aux1_dim]);   // AUX1 bei F11
        if (cv46_f12map & 0x10) analogWrite(LCAB_PIN, ((FuncState & FN_BIT_12) >> 3) * dimArray[cv_aux1_dim]);   // AUX1 bei F12

        if (cv43_f9map & 0x20) analogWrite(AUX2_PIN, (FuncState & FN_BIT_09) * dimArray[cv_aux2_dim]);           // AUX2 bei F9
        if (cv44_f10map & 0x20) analogWrite(AUX2_PIN, ((FuncState & FN_BIT_10) >> 1) * dimArray[cv_aux2_dim]);   // AUX2 bei F10
        if (cv45_f11map & 0x20) analogWrite(AUX2_PIN, ((FuncState & FN_BIT_11) >> 2) * dimArray[cv_aux2_dim]);   // AUX2 bei F11
        if (cv46_f12map & 0x20) analogWrite(AUX2_PIN, ((FuncState & FN_BIT_12) >> 3) * dimArray[cv_aux2_dim]);   // AUX2 bei F12

        if (cv43_f9map & 0x40) analogWrite(AUX3_PIN, (FuncState & FN_BIT_09) * dimArray[cv_aux3_dim]);           // AUX3 bei F9
        if (cv44_f10map & 0x40) analogWrite(AUX3_PIN, ((FuncState & FN_BIT_10) >> 1) * dimArray[cv_aux3_dim]);   // AUX3 bei F10
        if (cv45_f11map & 0x40) analogWrite(AUX3_PIN, ((FuncState & FN_BIT_11) >> 2) * dimArray[cv_aux3_dim]);   // AUX3 bei F11
        if (cv46_f12map & 0x40) analogWrite(AUX3_PIN, ((FuncState & FN_BIT_12) >> 3) * dimArray[cv_aux3_dim]);   // AUX3 bei F12

        if (cv43_f9map & 0x80) analogWrite(AUX4_PIN, (FuncState & FN_BIT_09) * dimArray[cv_aux4_dim]);           // AUX4 bei F9
        if (cv44_f10map & 0x80) analogWrite(AUX4_PIN, ((FuncState & FN_BIT_10) >> 1) * dimArray[cv_aux4_dim]);   // AUX4 bei F10
        if (cv45_f11map & 0x80) analogWrite(AUX4_PIN, ((FuncState & FN_BIT_11) >> 2) * dimArray[cv_aux4_dim]);   // AUX4 bei F11
        if (cv46_f12map & 0x80) analogWrite(AUX4_PIN, ((FuncState & FN_BIT_12) >> 3) * dimArray[cv_aux4_dim]);   // AUX4 bei F12
        break;

      case FN_13_20:
        break;

      case FN_21_28:
        break;
		
	  default:
	    break;
    }
}
