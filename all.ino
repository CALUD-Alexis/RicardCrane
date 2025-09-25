#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <Servo.h>

LiquidCrystal_I2C lcd(0x27, 20, 4); // Vérifie ton adresse I2C (0x27 ou 0x3F)

// ===== Joystick =====
const int pinX = A0;
const int pinY = A1;
const int pinSW = 2;

// ===== Moteurs HW-095A =====
const int M1_IN1 = 8;
const int M1_IN2 = 9;
const int M2_IN1 = 10;
const int M2_IN2 = 11;

// ===== Servo et relais pour mode libre =====
Servo servoMotor;
int servoAngle = 90; // Position initiale du servo
int step = 5;        // Pas de mouvement
int tolerance = 50;  // Zone morte autour du centre
const int relais1 = 7;
const int relais2 = 6; // Remplacé alim2 pour éviter conflit
const int servoPin = 3;

// ===== Alimentation =====
const int alim = 4;
const int alim2 = 12;
const int alim3 = 13;
const int alim4 = 5;

// ===== Capteur ultrason =====
const int trigPin = A2;
const int echoPin = A3;

// ===== Variables menu =====
int menu = 0;       // 0=menu principal, 1=distribution, 2=roulette russe, 3=mode libre, 4=verin
int menuIndex = 0;
int pompeSelection = 1;
int quantite = 5;
int jeuOption = 0;

// Pour rafraîchissement LCD
int lastMenu = -1;

void setup() {
  // Moteurs
  pinMode(M1_IN1, OUTPUT);
  pinMode(M1_IN2, OUTPUT);
  pinMode(M2_IN1, OUTPUT);
  pinMode(M2_IN2, OUTPUT);
  digitalWrite(M1_IN1, LOW);
  digitalWrite(M1_IN2, LOW);
  digitalWrite(M2_IN1, LOW);
  digitalWrite(M2_IN2, LOW);

  // Joystick
  pinMode(pinSW, INPUT_PULLUP);

  // Alimentation
  pinMode(alim, OUTPUT); digitalWrite(alim, HIGH);
  pinMode(alim2, OUTPUT); digitalWrite(alim2, HIGH);
  pinMode(alim3, OUTPUT); digitalWrite(alim3, HIGH);
  pinMode(alim4, OUTPUT); digitalWrite(alim4, HIGH);

  // Servo
  servoMotor.attach(servoPin);
  servoMotor.write(servoAngle);

  // Relais
  pinMode(relais1, OUTPUT);
  pinMode(relais2, OUTPUT);
  digitalWrite(relais1, LOW);
  digitalWrite(relais2, LOW);

  // LCD
  lcd.init();
  lcd.backlight();
  lcd.setCursor(0,0);
  lcd.print("Machine a Ricard");
  delay(1500);

  // Ultrason
  pinMode(trigPin, OUTPUT);
  pinMode(echoPin, INPUT);

  randomSeed(analogRead(A2));
}

// ===== Fonctions =====
int lireJoystickY() {
  int y = analogRead(pinY);
  if(y < 400) return -1; // haut
  else if(y > 600) return 1; // bas
  return 0; // centre
}

bool boutonAppuye() {
  return digitalRead(pinSW) == LOW;
}

// ===== LOOP =====
void loop() {
  int deplacement = lireJoystickY();
  bool sw = boutonAppuye();

  // ===== MENU PRINCIPAL =====
  if(menu == 0){
    if(lastMenu != 0){ lcd.clear(); lastMenu=0; }

    lcd.setCursor(0,0);
    lcd.print(menuIndex==0?">Distribution":" Distribution");
    lcd.setCursor(0,1);
    lcd.print(menuIndex==1?">Roulette russe":" Roulette russe");
    lcd.setCursor(0,2);
    lcd.print(menuIndex==2?">Mode libre":" Mode libre");
    lcd.setCursor(0,3);
    lcd.print(menuIndex==3?">Verin":" Verin");

    // navigation
    if(deplacement==-1 && menuIndex>0){ menuIndex--; delay(200);}
    if(deplacement==1 && menuIndex<3){ menuIndex++; delay(200);}

    if(sw){
      menu = menuIndex + 1; // 1=Distribution, 2=Jeu, 3=Mode libre, 4=Verin
      menuIndex = 0;
      while(boutonAppuye());
    }
  }

  // ===== DISTRIBUTION CLASSIQUE =====
  else if(menu == 1){
    if(lastMenu != 1){ lcd.clear(); lastMenu=1; }

    int x = analogRead(pinX);
    int y = analogRead(pinY);

    if (x < 400) pompeSelection = 1;
    else if (x > 600) pompeSelection = 2;

    if(y < 400 && quantite < 60) quantite++;
    if(y > 600 && quantite > 1) quantite--;

    lcd.setCursor(0,0);
    lcd.print("Pompe: P"); lcd.print(pompeSelection);
    lcd.setCursor(0,1);
    lcd.print("Quantite: "); lcd.print(quantite); lcd.print(" s");
    lcd.setCursor(0,3);
    lcd.print("cliquer ...");

    if(sw){
      lcd.clear();
      lcd.setCursor(0,0);
      lcd.print("Pompe "); lcd.print(pompeSelection); lcd.print(" active...");

      if(pompeSelection == 1){
        digitalWrite(M1_IN1,HIGH); digitalWrite(M1_IN2,LOW);
        delay(quantite*1000);
        digitalWrite(M1_IN1,LOW); digitalWrite(M1_IN2,LOW);
      } else {
        digitalWrite(M2_IN1,HIGH); digitalWrite(M2_IN2,LOW);
        delay(quantite*1000);
        digitalWrite(M2_IN1,LOW); digitalWrite(M2_IN2,LOW);
      }

      lcd.clear();
      lcd.setCursor(0,0);
      lcd.print("Distribution OK");
      delay(1000);
      while(boutonAppuye());
    }

    if(sw && deplacement==0){ menu=0; while(boutonAppuye());}
    delay(200);
  }

  // ===== JEU ROULETTE =====
  else if(menu == 2){
    if(lastMenu != 2){ lcd.clear(); lastMenu=2; }

    lcd.setCursor(0,0);
    lcd.print(menuIndex==0?">Multi joueurs":" Multi joueurs");
    lcd.setCursor(0,1);
    lcd.print(menuIndex==1?">Aleatoire":" Aleatoire");

    if(deplacement==-1 && menuIndex>0){ menuIndex--; delay(200);}
    if(deplacement==1 && menuIndex<1){ menuIndex++; delay(200);}

    if(sw){
      jeuOption = menuIndex+1;
      while(boutonAppuye());

      // Multi joueurs
      if(jeuOption==1){
        int joueurs = 2;
        lcd.clear(); lcd.setCursor(0,0); lcd.print("Nb joueurs:");
        while(!boutonAppuye()){
          int dy = lireJoystickY();
          if(dy==-1 && joueurs<10){ joueurs++; delay(200);}
          if(dy==1 && joueurs>2){ joueurs--; delay(200);}
          lcd.setCursor(0,1); lcd.print("   "); lcd.setCursor(0,1); lcd.print(joueurs);
        }
        while(boutonAppuye());
        int gagnant = random(1,joueurs+1);
        lcd.clear(); lcd.setCursor(0,0); lcd.print("Joueur "); lcd.print(gagnant); lcd.print(" choisi!");
        delay(3000);

        digitalWrite(M1_IN1,HIGH); digitalWrite(M1_IN2,LOW);
        delay(1000); digitalWrite(M1_IN1,LOW); digitalWrite(M1_IN2,LOW);

        digitalWrite(M2_IN1,HIGH); digitalWrite(M2_IN2,LOW);
        delay(2000); digitalWrite(M2_IN1,LOW); digitalWrite(M2_IN2,LOW);
      }

      // Aleatoire
      if(jeuOption==2){
        int t1 = random(0,4)*1000;
        int t2 = random(0,4)*1000;
        lcd.clear(); lcd.setCursor(0,0); lcd.print("T1="); lcd.print(t1/1000); lcd.print("s T2="); lcd.print(t2/1000); lcd.print("s");

        digitalWrite(M1_IN1,HIGH); digitalWrite(M1_IN2,LOW);
        delay(t1); digitalWrite(M1_IN1,LOW); digitalWrite(M1_IN2,LOW);

        digitalWrite(M2_IN1,HIGH); digitalWrite(M2_IN2,LOW);
        delay(t2); digitalWrite(M2_IN1,LOW); digitalWrite(M2_IN2,LOW);
      }

      menu = 0; menuIndex=0;
    }
  }

  // ===== MODE LIBRE =====
  else if(menu == 3){
    if(lastMenu != 3){ lcd.clear(); lastMenu=3; lcd.setCursor(0,0); lcd.print("Mode Libre"); }

    int xValue = analogRead(pinX);
    int yValue = analogRead(pinY);

    // Servo (X)
    int deltaX = xValue - 512;
    if (deltaX > tolerance) servoAngle += step;
    else if (deltaX < -tolerance) servoAngle -= step;
    servoAngle = constrain(servoAngle,0,180);
    servoMotor.write(servoAngle);

    // Relais (Y)
    int deltaY = yValue - 512;
    if(deltaY > tolerance) { digitalWrite(relais1,HIGH); digitalWrite(relais2,LOW);}
    else if(deltaY < -tolerance) { digitalWrite(relais1,LOW); digitalWrite(relais2,HIGH);}
    else { digitalWrite(relais1,LOW); digitalWrite(relais2,LOW); }

    lcd.setCursor(0,1);
    lcd.print("Servo: "); lcd.print(servoAngle);
    lcd.setCursor(0,2);
    lcd.print("R1: "); lcd.print(deltaY>tolerance? "ON ":"OFF");
    lcd.print(" R2: "); lcd.print(deltaY<-tolerance? "ON ":"OFF");

    // Bouton pour quitter le mode libre
    if(sw){
      digitalWrite(relais1,LOW);
      digitalWrite(relais2,LOW);
      menu=0; menuIndex=0;
      while(boutonAppuye());
    }

    delay(20);
  }

  // ===== MODE VERIN =====
else if(menu == 4){
  if(lastMenu != 4){ 
    lcd.clear(); 
    lastMenu=4; 
    lcd.setCursor(0,0); 
    lcd.print("Mode Verin"); 

    // Remise a zero du verin (D7)
    lcd.setCursor(0,1);
    lcd.print("Reset en cours...");
    digitalWrite(relais1, HIGH); // D7
    delay(2000);
    digitalWrite(relais1, LOW);
    lcd.setCursor(0,2);
    lcd.print("Verin a zero !");
    delay(1000);
    lcd.clear();
  }

  static int dixieme = 0; // distance en dixiemes de cm (0 à 50)

  int dy = lireJoystickY();
  if(dy == -1 && dixieme < 50){ dixieme++; delay(70); }   // monter
  if(dy == 1 && dixieme > 0){ dixieme--; delay(70); }     // descendre

  float distance = dixieme / 10.0; // en cm

  lcd.setCursor(0,0);
  lcd.print("Choisir distance");
  lcd.setCursor(0,1);
  lcd.print("Pos: "); 
  lcd.print(distance,1); // affiche 1 décimale
  lcd.print(" cm   ");
  lcd.setCursor(0,3);
  lcd.print("Cliquer pour valider");

  if(sw){
    // calcul du temps
    float temps = distance * 0.334 * 1000; // en ms

    lcd.clear();
    lcd.setCursor(0,0);
    lcd.print("Deplacement...");
    lcd.setCursor(0,1);
    lcd.print(distance,1); lcd.print(" cm");

    digitalWrite(relais2, HIGH); // D6 = avance
    delay((int)temps);
    digitalWrite(relais2, LOW);

    lcd.setCursor(0,2);
    lcd.print("OK !");
    delay(1000);

    menu=0; 
    menuIndex=0;
    while(boutonAppuye());
  }
}


}
