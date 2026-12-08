#include <Keyboard.h>


// =====================================================
// CONFIGURATION
// =====================================================

const bool DEBUG = true;


// MT8870
const byte PIN_Q1  = 2;
const byte PIN_Q2  = 3;
const byte PIN_Q3  = 4;
const byte PIN_Q4  = 5;
const byte PIN_STD = 6;


// LED
const byte LED_PIN = LED_BUILTIN;


// STD filtering (edge debounce)
const unsigned long STD_FILTER = 20;

// if STD stays low longer than this with no new edge, we consider the tone finished
const unsigned long RELEASE_TIMEOUT = 60;



// =====================================================
// PASSWORD / LOCK
// =====================================================

// Password sent via DTMF. Allowed characters: 0-9 * # A B C D
// (the keyboard stays LOCKED after power-up until this is received)
const char PASSWORD[] = "1234";

// no DTMF tone for this long -> keyboard locks again
const unsigned long LOCK_TIMEOUT = 60000UL;

// max pause between two password digits (longer pause = start over)
const unsigned long PASS_DIGIT_TIMEOUT = 5000UL;

// LED while locked: short flash every LOCK_BLINK_PERIOD ms
const unsigned long LOCK_BLINK_PERIOD = 2000UL;
const unsigned long LOCK_BLINK_ON     = 50UL;

// Lock-on-request code (works while unlocked). Allowed characters: 0-9 * # A B C D
// NOTE: tones of the code are executed as normal keys until the code is complete
//       (e.g. with "*0#" the * and 0 press their keys before # locks).
//       A-D codes (e.g. "DDD") send no keys: they only switch profiles and that
//       is undone on lock, so the profile stays as it was.
const char LOCK_CODE[] = "*0#";

// max pause between two lock code characters (longer pause = start over)
const unsigned long LOCK_CODE_TIMEOUT = 3000UL;

const byte PASS_LEN = sizeof(PASSWORD) - 1;
const byte LOCK_LEN = sizeof(LOCK_CODE) - 1;

static_assert(PASS_LEN > 0, "PASSWORD must not be empty");
static_assert(LOCK_LEN > 0, "LOCK_CODE must not be empty");



// =====================================================
// PROFILES
// =====================================================

const char* profileName[4] =
{
  "P1",
  "P2",
  "P3",
  "P4"
};


byte activeProfile = 0;



// =====================================================
// KEY ACTION
// =====================================================

struct KeyAction
{
  uint8_t key;
  bool special;
};



// =====================================================
// PROFILE P1 MAPPING
// DuckStation: D-Pad + Face buttons + L1/L2/R1/R2
// =====================================================

KeyAction profileP1[16] =
{
  {KEY_DOWN_ARROW,true},  //0 - D-Pad Down
  {'1',false},            //1 - L2
  {'a',false},            //2 - Triangle
  {'3',false},            //3 - R2
  {'q',false},            //4 - L1
  {'z',false},            //5 - Circle
  {'e',false},            //6 - R1
  {KEY_LEFT_ARROW,true},  //7 - D-Pad Left
  {KEY_UP_ARROW,true},    //8 - D-Pad Up
  {KEY_RIGHT_ARROW,true}, //9 - D-Pad Right
  {'x',false},            //* - Cross
  {'s',false},            //# - Square
  {0,false},   //A
  {0,false},   //B
  {0,false},   //C
  {0,false}    //D
};



// =====================================================
// PROFILE P2 MAPPING
// =====================================================

KeyAction profileP2[16] =
{
  {KEY_DOWN_ARROW,true},  //0 - D-Pad Down
  {KEY_LEFT_ARROW,true},  //1 - D-Pad Left
  {KEY_RIGHT_ARROW,true}, //2 - D-Pad Right
  {'3',false},            //3 - R2
  {'q',false},            //4 - L1
  {'z',false},            //5 - Circle
  {'e',false},            //6 - R1
  {'a',false},            //7 - Triangle
  {KEY_UP_ARROW,true},    //8 - D-Pad Up
  {'x',false},            //9 - Cross
  {'1',false},            //* - L2
  {'s',false},            //# - Square
  {0,false},
  {0,false},
  {0,false},
  {0,false}
};



// =====================================================
// PROFILE P3 MAPPING
// Radio keypad (3 rows x 4 columns).
// D-Pad keeps the P1 shape (Left Up Right + Down below Up),
// Cross and Square stay on * and # like in P1, Circle is on 0.
//
//   1 = L1         2 = Triangle   3 = R1           * = Cross
//   4 = D-Pad Left 5 = D-Pad Up   6 = D-Pad Right  0 = Circle
//   7 = L2         8 = D-Pad Down 9 = R2           # = Square
// =====================================================

KeyAction profileP3[16] =
{
  {'z',false},            //0 - Circle
  {'q',false},            //1 - L1
  {'a',false},            //2 - Triangle
  {'e',false},            //3 - R1
  {KEY_LEFT_ARROW,true},  //4 - D-Pad Left
  {KEY_UP_ARROW,true},    //5 - D-Pad Up
  {KEY_RIGHT_ARROW,true}, //6 - D-Pad Right
  {'1',false},            //7 - L2
  {KEY_DOWN_ARROW,true},  //8 - D-Pad Down
  {'3',false},            //9 - R2
  {'x',false},            //* - Cross
  {'s',false},            //# - Square
  {0,false},   //A
  {0,false},   //B
  {0,false},   //C
  {0,false}    //D
};



// =====================================================
// PROFILE P4 MAPPING
// =====================================================

KeyAction profileP4[16] =
{
  {'0',false},
  {'1',false},
  {'2',false},
  {'3',false},
  {'4',false},
  {'5',false},
  {'6',false},
  {'7',false},
  {'8',false},
  {'9',false},
  {'*',false},
  {'#',false},
  {0,false},
  {0,false},
  {0,false},
  {0,false}
};



KeyAction* profiles[4] =
{
  profileP1,
  profileP2,
  profileP3,
  profileP4
};



// =====================================================
// MT8870 TABLE
// Q4 Q3 Q2 Q1
// =====================================================

const byte mt8870Map[16] =
{
  15,
   1,
   2,
   3,
   4,
   5,
   6,
   7,
   8,
   9,
   0,
  10,
  11,
  12,
  13,
  14
};

// =====================================================
// VARIABLES
// =====================================================

bool keyPressed = false;

uint8_t currentKey = 0;
bool currentSpecial = false;

// last DTMF code currently being "held" (0-15), 255 = none
uint8_t heldDtmf = 255;

// time of the last detected STD activity (last "sign of life" for the tone)
unsigned long lastToneSeen = 0;


// STD detection
bool lastSTD = false;
unsigned long lastSTDChange = 0;


// lock state
bool locked = true;                  // starts locked after power-up

char passBuf[PASS_LEN];              // last received DTMF characters
byte passCount = 0;

char lockBuf[LOCK_LEN];              // last received DTMF characters (lock code)
byte lockProf[LOCK_LEN];             // profile active before each of them
byte lockCount = 0;

// last sign of DTMF activity (tone start or tone still present)
unsigned long lastActivity = 0;

// DTMF code (0-15) -> character, same order as mt8870Map output
const char dtmfChar[16] =
{
  '0','1','2','3','4','5','6','7','8','9','*','#','A','B','C','D'
};



// =====================================================
// LED STATE MACHINE
// =====================================================

bool ledRunning = false;
bool ledState = false;

byte ledTarget = 0;
byte ledCounter = 0;

unsigned long ledTimer = 0;

const unsigned long LED_INTERVAL = 120;



void startProfileLED(byte profile)
{
  ledTarget = profile + 1;
  ledCounter = 0;

  ledState = false;
  ledRunning = true;

  ledTimer = millis();

  digitalWrite(LED_PIN, LOW);
}



void updateLED()
{
  if(!ledRunning)
    return;


  unsigned long now = millis();


  if(now - ledTimer >= LED_INTERVAL)
  {
    ledTimer = now;


    ledState = !ledState;

    digitalWrite(LED_PIN, ledState);


    if(!ledState)
    {
      ledCounter++;


      if(ledCounter >= ledTarget)
      {
        ledRunning = false;
        digitalWrite(LED_PIN, LOW);
      }
    }
  }
}



// =====================================================
// RELEASE CURRENT KEY (safe, always)
// =====================================================

void releaseCurrentKey()
{
  if(!keyPressed)
    return;

  if(currentSpecial)
    Keyboard.release(currentKey);
  else
    Keyboard.release((char)currentKey);

  keyPressed = false;

  if(DEBUG)
  {
    Serial.println("Key released");
  }
}



// =====================================================
// SETUP
// =====================================================

void setup()
{
  pinMode(PIN_Q1, INPUT);
  pinMode(PIN_Q2, INPUT);
  pinMode(PIN_Q3, INPUT);
  pinMode(PIN_Q4, INPUT);
  pinMode(PIN_STD, INPUT);

  pinMode(LED_PIN, OUTPUT);


  if(DEBUG)
  {
    Serial.begin(115200);

    unsigned long t = millis();
    while(!Serial && (millis() - t < 3000))
    {
    }

    Serial.println();
    Serial.println("MT8870 DTMF Keyboard (hold-mode)");
    Serial.println("Active profile: P1");
    Serial.println("Keyboard LOCKED - waiting for password");
  }


  Keyboard.begin();
}




// =====================================================
// READ DTMF
// =====================================================

byte readDTMF()
{

  byte raw =
    (digitalRead(PIN_Q4) << 3) |
    (digitalRead(PIN_Q3) << 2) |
    (digitalRead(PIN_Q2) << 1) |
     digitalRead(PIN_Q1);


  return mt8870Map[raw];
}




// =====================================================
// SWITCH PROFILE
// =====================================================

void changeProfile(byte profile)
{

  if(profile > 3)
    return;

  // release key if held during switch
  releaseCurrentKey();
  heldDtmf = 255; // reset held-key tracking as well

  activeProfile = profile;


  startProfileLED(profile);


  if(DEBUG)
  {
    Serial.print("Profile: ");
    Serial.println(profileName[profile]);
  }
}




// =====================================================
// SEND / HOLD KEY
// =====================================================

void pressKey(KeyAction action)
{

  if(action.key == 0)
    return;

  // if the key is changing, release the previous one first
  releaseCurrentKey();


  currentKey = action.key;
  currentSpecial = action.special;


  if(action.special)
    Keyboard.press(action.key);

  else
    Keyboard.press((char)action.key);


  keyPressed = true;


  if(DEBUG)
  {
    Serial.print("Key DOWN: ");

    if(action.special)
      Serial.println("SPECIAL");

    else
      Serial.println((char)action.key);
  }

}



// =====================================================
// LOCK / UNLOCK
// =====================================================

void lockKeyboard()
{
  releaseCurrentKey();
  heldDtmf = 255;

  locked = true;
  passCount = 0;
  lockCount = 0;

  // cancel a running profile blink, the lock flash takes over
  ledRunning = false;

  if(DEBUG)
  {
    Serial.println("LOCKED");
  }
}



void unlockKeyboard(unsigned long now)
{
  locked = false;
  passCount = 0;
  lockCount = 0;
  lastActivity = now;

  // confirm with the LED: blink = active profile number
  startProfileLED(activeProfile);

  if(DEBUG)
  {
    Serial.println("UNLOCKED");
  }
}



// feed one received DTMF code into the password check
// (sliding window = compares the last PASS_LEN characters)
void handlePassword(byte dtmf, unsigned long now)
{
  // too long pause since the previous tone -> start over
  if(now - lastActivity > PASS_DIGIT_TIMEOUT)
    passCount = 0;


  char c = dtmfChar[dtmf];


  if(passCount < PASS_LEN)
  {
    passBuf[passCount++] = c;
  }
  else
  {
    // drop the oldest character, append the newest
    memmove(passBuf, passBuf + 1, PASS_LEN - 1);
    passBuf[PASS_LEN - 1] = c;
  }


  if(passCount == PASS_LEN && memcmp(passBuf, PASSWORD, PASS_LEN) == 0)
  {
    unlockKeyboard(now);
  }
}



// feed one received DTMF code into the lock-on-request check
// returns true if the code was completed (keyboard is locked, tone consumed)
bool handleLockCode(byte dtmf, unsigned long now)
{
  // too long pause since the previous tone -> start over
  if(now - lastActivity > LOCK_CODE_TIMEOUT)
    lockCount = 0;


  char c = dtmfChar[dtmf];


  // remember the profile that was active BEFORE this tone
  if(lockCount < LOCK_LEN)
  {
    lockBuf[lockCount]  = c;
    lockProf[lockCount] = activeProfile;
    lockCount++;
  }
  else
  {
    memmove(lockBuf,  lockBuf  + 1, LOCK_LEN - 1);
    memmove(lockProf, lockProf + 1, LOCK_LEN - 1);
    lockBuf[LOCK_LEN - 1]  = c;
    lockProf[LOCK_LEN - 1] = activeProfile;
  }


  if(lockCount == LOCK_LEN && memcmp(lockBuf, LOCK_CODE, LOCK_LEN) == 0)
  {
    // undo profile switches made by the code (A-D) itself
    activeProfile = lockProf[0];

    lockKeyboard();
    return true;
  }

  return false;
}



// short flash every LOCK_BLINK_PERIOD while locked
// (waits until a profile blink sequence is finished)
void updateLockLED(unsigned long now)
{
  if(!locked || ledRunning)
    return;

  digitalWrite(LED_PIN, (now % LOCK_BLINK_PERIOD) < LOCK_BLINK_ON);
}



// =====================================================
// LOOP
// =====================================================

void loop()
{

  unsigned long now = millis();



  // ---------------------------------------------
  // LED
  // ---------------------------------------------

  updateLED();
  updateLockLED(now);



  // ---------------------------------------------
  // AUTO-LOCK after LOCK_TIMEOUT without any DTMF
  // ---------------------------------------------

  if(!locked && (now - lastActivity >= LOCK_TIMEOUT))
  {
    lockKeyboard();
  }



  // ---------------------------------------------
  // TIMEOUT RELEASE
  // if we don't see any new STD activity for the
  // current tone for longer than RELEASE_TIMEOUT,
  // we consider the tone finished (phone released
  // the button)
  // ---------------------------------------------

  if(keyPressed && (now - lastToneSeen >= RELEASE_TIMEOUT))
  {
    releaseCurrentKey();
    heldDtmf = 255;
  }




  // ---------------------------------------------
  // STD - edge detection / tone refresh
  // ---------------------------------------------

  bool std = digitalRead(PIN_STD);



  if(std && !lastSTD)
  {

    if(now - lastSTDChange >= STD_FILTER)
    {

      byte dtmf = readDTMF();


      lastSTDChange = now;
      lastToneSeen  = now;   // still alive, tone is still coming in



      if(DEBUG)
      {
        Serial.print("DTMF=");
        Serial.println(dtmf);
      }



      // locked -> every tone goes only to the password check
      if(locked)
      {
        handlePassword(dtmf, now);
      }


      // lock-on-request code completed -> locked, tone consumed
      else if(handleLockCode(dtmf, now))
      {
      }


      // A = P1
      else if(dtmf == 12)
      {
        changeProfile(0);
      }


      // B = P2
      else if(dtmf == 13)
      {
        changeProfile(1);
      }


      // C = P3
      else if(dtmf == 14)
      {
        changeProfile(2);
      }


      // D = P4
      else if(dtmf == 15)
      {
        changeProfile(3);
      }


      // digits, *, #
      else
      {

        if(dtmf != heldDtmf)
        {
          // new/different tone -> press new key
          heldDtmf = dtmf;

          KeyAction action =
            profiles[activeProfile][dtmf];

          pressKey(action);
        }
        // if dtmf == heldDtmf, we're just refreshing
        // lastToneSeen (keep holding the key),
        // nothing needs to be sent again
      }

    }
  }
  else if(std)
  {
    // STD stays HIGH -> tone is still running, refresh the "life signal"
    lastToneSeen = now;
  }



  // tone present (or just started) = activity -> restarts the lock timer
  if(std)
    lastActivity = now;


  lastSTD = std;

}
