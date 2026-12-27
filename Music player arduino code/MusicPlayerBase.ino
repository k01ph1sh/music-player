
#include <SPI.h>
#include <MFRC522.h>
#include "Arduino.h"
#include "DFRobotDFPlayerMini.h"
#include <Servo.h>

#if (defined(ARDUINO_AVR_UNO) || defined(ESP8266))   // Using a soft serial port
#include <SoftwareSerial.h>
SoftwareSerial softSerial(/*rx =*/5, /*tx =*/6);
#define FPSerial softSerial
#else
#define FPSerial Serial1
#endif

#define RST_PIN         9          // Configurable, see typical pin layout above
#define SS_PIN          10         // Configurable, see typical pin layout above

//Variable Initializations
DFRobotDFPlayerMini myDFPlayer;
const int maxVolume = 27;
const int startingVolume = 15;
const int playButtonPin = 0;
const int pauseButtonPin = 2;
const int shuffleButtonPin = 3;
const int randomNoisePin = A5;
const int volumeUpButtonPin = A1;
const int volumeDownButtonPin = A0;




MFRC522 mfrc522(SS_PIN, RST_PIN);  // Create MFRC522 instance

int recognizedCardArray[3][4]{
  {212, 9, 105, 227,},
  {196, 254, 255, 227,},
  {196, 247, 226, 227,},
};

const int CARDCOUNT = 3;

void playFolder(int folderNumber);
void DFCommandDelay();
bool waitUntilTagScan();
bool pausedWaiting ();
void arrayShuffle(int array[], int size);
void fillArray(int array[], int size);
void playShuffled(int folderNumber, int shuffledArray[], int fileCount);
void volumeButtons();



void setup() {
	Serial.begin(9600);		// Initialize serial communications with the PC
	while (!Serial);		// Do nothing if no serial port is opened (added for Arduinos based on ATMEGA32U4)
	SPI.begin();			// Init SPI bus
	mfrc522.PCD_Init();		// Init MFRC522
	delay(4);				// Optional delay. Some board do need more time after init to be ready, see Readme
	mfrc522.PCD_DumpVersionToSerial();	// Show details of PCD - MFRC522 Card Reader details
	Serial.println(F("Scan PICC to see UID, SAK, type, and data blocks..."));
  FPSerial.begin(9600);
  delay(1000);

  pinMode(playButtonPin ,INPUT_PULLUP);
  pinMode(pauseButtonPin ,INPUT_PULLUP);
  pinMode(shuffleButtonPin ,INPUT_PULLUP);
  pinMode(randomNoisePin, INPUT);
  pinMode(volumeUpButtonPin, INPUT_PULLUP);
  pinMode(volumeDownButtonPin, INPUT_PULLUP);

  if (!myDFPlayer.begin(FPSerial)) {
  Serial.println("DFPlayer failed!");
  while (true);
  }
  myDFPlayer.volume(startingVolume);
  myDFPlayer.EQ(DFPLAYER_EQ_NORMAL);
  //myDFPlayer.EQ(DFPLAYER_EQ_POP);
  //myDFPlayer.EQ(DFPLAYER_EQ_ROCK);
  //myDFPlayer.EQ(DFPLAYER_EQ_JAZZ);
  //myDFPlayer.EQ(DFPLAYER_EQ_CLASSIC);
  //myDFPlayer.EQ(DFPLAYER_EQ_BASS);
  randomSeed(analogRead(A0));

  myDFPlayer.play(1);
  delay(500);

}

int  searchCardData(byte uid[], byte size){
  int matchedCardNumber = 255;
  for(byte cardIndex= 0; cardIndex<CARDCOUNT; cardIndex++){
    bool cardMatched = true; 
    for(byte cardNumberIndex = 0; cardNumberIndex<size; cardNumberIndex++){

      if(recognizedCardArray[cardIndex][cardNumberIndex] != uid[cardNumberIndex]){
        cardMatched = false;
        break;
        }

    }
    if(cardMatched){
      matchedCardNumber = cardIndex;
      return matchedCardNumber;
      }
  }
  return matchedCardNumber;
}

void loop() {

	if(digitalRead(playButtonPin) == LOW){

    bool tagScanned = waitUntilTagScan();
    if(!tagScanned){
      return;
    }

    mfrc522.PICC_ReadCardSerial();
    int cardNumber = (searchCardData(mfrc522.uid.uidByte, mfrc522.uid.size)+1);
    playFolder(cardNumber);
  }

  if(digitalRead(shuffleButtonPin) == LOW){
    Serial.println(F("shuffle Button Pressed."));

    bool tagScanned = waitUntilTagScan();
    if(!tagScanned){
      return;
    }
    mfrc522.PICC_ReadCardSerial();

    int cardNumber = (searchCardData(mfrc522.uid.uidByte, mfrc522.uid.size)+1);
    Serial.println(myDFPlayer.readFileCountsInFolder(cardNumber));
    DFCommandDelay();

    int numberOfFiles = myDFPlayer.readFileCountsInFolder(cardNumber);
    DFCommandDelay();
    int shufflePlaylistArray[numberOfFiles] = {};

    arrayShuffle(shufflePlaylistArray, numberOfFiles);

    playShuffled(cardNumber, shufflePlaylistArray, numberOfFiles);

  }


}

void playFolder(int folderNumber){
  Serial.print("Play Button pressed");
  myDFPlayer.play(2);
  delay(1000);
  int songIndex = 1;

  Serial.println(myDFPlayer.readFileCountsInFolder(folderNumber));
  DFCommandDelay();

  int fileCount = myDFPlayer.readFileCountsInFolder(folderNumber);
  DFCommandDelay();

  myDFPlayer.playFolder(folderNumber, 1);

  while(true){
  
    if(digitalRead(pauseButtonPin) == LOW){
      int continuePlaying = pausedWaiting();
      if(!continuePlaying){
        return;
      }
    }

    delay(500);

    volumeButtons();

    if(!myDFPlayer.available()){
      continue;
    }
    if(myDFPlayer.readType() != DFPlayerPlayFinished){
      continue;
    }
    if(++songIndex>fileCount){
      return;
    }
    Serial.println("Playing Next Song");
    myDFPlayer.next();
  }
}

void DFCommandDelay(){
  delay(200);
}



bool waitUntilTagScan(){
  unsigned long millisBreakPeriod = 5000;
  unsigned long startingMillis = millis();

  while(true){
    if(millis() - startingMillis > millisBreakPeriod){
      Serial.println("TIMEOUT no tag found");
      return false;
    }
    if(!mfrc522.PICC_IsNewCardPresent()){
      continue;
    }

    if(!mfrc522.PICC_ReadCardSerial()){
      continue;
    }

    return true;

    }
}

bool pausedWaiting(){
  Serial.print("Pause button pressed");
  myDFPlayer.pause();
  while(digitalRead(pauseButtonPin) == LOW){
    delay(5);
  }
  while(true){    
    if(digitalRead(playButtonPin) == HIGH && digitalRead(pauseButtonPin) == HIGH){
      continue;
    }
    if(digitalRead(playButtonPin) == LOW){
      myDFPlayer.start();
      Serial.println("Paused Funtion returning true");
      return true;
    }
    if(digitalRead(pauseButtonPin) == LOW){
      Serial.println("Pasued Function returning False");
      myDFPlayer.play(4);
      return false;
    }
  }

  
}

void arrayShuffle(int array[], int size){
  for(int i = 0; i<size; i++){
    array[i] = (i+1);
  }
  for(int i = 0; i<size; i++){
    int shufflePosition = random(0, size);
    //Serial.print("Shuffling to: ");
    //Serial.println(shufflePosition);
    int temporaryIntStorage = array[shufflePosition];
    array[shufflePosition] = array[i];
    array[i] = temporaryIntStorage;
  }
  for(int i = 0; i<size; i++){
    Serial.println(array[i]);
  }
}

void arrayFill() {
  
}

void playShuffled(int folderNumber, int shuffledArray[], int fileCount){ 
  myDFPlayer.play(2);
  delay(1000);
  int songIndex = 0; 
  myDFPlayer.playFolder(folderNumber, shuffledArray[0]); 
  while(true){ 
    if(digitalRead(pauseButtonPin) == LOW){
     int continuePlaying = pausedWaiting(); 
      if(!continuePlaying){ 
      return; 
      } 
    }

    volumeButtons();

    if(!myDFPlayer.available()){ 
      continue; 
    } 

    if(myDFPlayer.readType() != DFPlayerPlayFinished){ 
      continue; 
    }

    if(++songIndex==fileCount){ 
      return; 
    } 

    myDFPlayer.playFolder(folderNumber, shuffledArray[songIndex]);
  } 
}


void volumeButtons() {

  int volumeDownButtonPosition = digitalRead(volumeDownButtonPin);
  int volumeUpButtonPosition = digitalRead(volumeUpButtonPin);
  

  if(volumeUpButtonPosition == HIGH && volumeDownButtonPosition == HIGH){
    return;
  }

  int currentVolume = myDFPlayer.readVolume();

  if(volumeDownButtonPosition == LOW){
    myDFPlayer.volumeDown();
    Serial.println("Volume Down");
    return;
  }
  if(volumeUpButtonPosition == LOW && currentVolume < maxVolume){
    myDFPlayer.volumeUp();
    Serial.println("Volume Up!");
    return;
  }
}

