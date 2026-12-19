#include <Arduino.h>
#include "stdio.h"

#define PRODUCT       "=-=-=-= Tester_670 =-=-=-="
#define MAJOR_VERSION "0"
#define MINOR_VERSION "2"
#define VERSION       ("v" MAJOR_VERSION "." MINOR_VERSION)

//#define DEBUG_DETAIL
#define _NANO
// 91% is safe : 120544
// 92% has error : 121192

#define SERIAL_SPEED    115200

// Global --------------
int pin_WData[4] = { A0, A1, A2, A3 };  //D1 D2 D3 D4
int pin_RData[4] = { 6, 7, 8, 9 };      //Q1 Q2 Q3 Q4

int pin_WAddr[2] = { 2, 3 };
int pin_RAddr[2] = { 10, 12 };

const int pin_WE = 4;
const int pin_RE = 5;
//const int pin_POWER = A6;

#ifdef _NANO
void DBG(String msg)          { Serial.print(msg); }
void DBGHEX(long int data)    { Serial.print( String(data, HEX) + " "); }
void DBG(int num)             { Serial.print( String(num) + " "); }
void DBGLN(String msg)        { Serial.println(msg); }
void DBGHEXLN(long int data)  { Serial.println( String(data, HEX) + " "); }
void DBGLN(int num)           { Serial.println( String(num) + " "); }
#else
void DBG(String msg)          { SerialUSB.print(msg); }
void DBGHEX(long int data)    { SerialUSB.print( String(data, HEX) + " "); }
void DBG(int num)             { SerialUSB.print( String(num) + " "); }
void DBGLN(String msg)        { SerialUSB.println(msg); }
void DBGHEXLN(long int data)  { SerialUSB.println( String(data, HEX) + " "); }
void DBGLN(int num)           { SerialUSB.println( String(num) + " "); }
#endif

void DUMP_BUF(uint8_t len, uint8_t *buf)
{
#ifdef _NANO
    for (int i = 0; i<len; i++) {
        Serial.print(buf[i], HEX);
        if( i % 32 == 31 )
            Serial.println("");
        else
            Serial.print(",");
    }
    Serial.println("");
#else
    for (int i = 0; i<len; i++) {
        SerialUSB.print(buf[i], HEX);
        if( i % 32 == 31 )
            SerialUSB.println("");
        else
            SerialUSB.print(",");
    }
    SerialUSB.println("");
#endif
}

void DBGPAUSE()
{
#ifdef _NANO
    while( Serial.available() == 0 );
    Serial.read();
#else
    while( SerialUSB.available() == 0 );
    SerialUSB.read();
#endif
}

/** 
 *  Writes a value pinCount bits long to the pins specified in the 3rd argument.
 */
void Write( byte value, int pinCount, int *pins )
{
#ifdef DEBUG_DETAIL  
    char buf[255];
    sprintf( buf, "W V[]=%x : ", value );
    DBG( buf );
#endif
    
    byte mask = 0x1;
    for( int i=0; i<pinCount; i++ )
    {
        int v = (value & mask) > 0 ? HIGH : LOW;
        mask <<= 1;

        digitalWrite( pins[i], v);
#ifdef DEBUG_DETAIL  
        DBG( v );
        DBG( "," );
#endif
    }
#ifdef DEBUG_DETAIL  
    DBGLN("");
#endif
}

/**
 * Reads value pinCount long from the pins specified in the 2nd argument.
 */
byte Read( int pinCount, int *pins )
{
#ifdef DEBUG_DETAIL  
    DBG( "R V[]=" );
#endif
    byte mask = 0x1, ret = 0;
    for( int i=0; i<pinCount; i++ )
    {
        int v = (digitalRead( pins[i] ) == LOW) ? 0 : 1;
        ret += (v * mask);
        mask <<= 1;
#ifdef DEBUG_DETAIL  
        DBG( v );
        DBG( "," );
#endif
    }
#ifdef DEBUG_DETAIL  
    DBG( ":" );
    DBGLN( ret );
#endif
    return ret;
}

/**
 * Write an data to a given address
 */
void Write670( byte addr, byte data )
{
    Write( addr, 2, pin_WAddr );
    Write( data, 4, pin_WData );

    // cycle the pin to initiate the write
    digitalWrite( pin_WE, LOW );
    delay(1);
    digitalWrite( pin_WE, HIGH );
}

/**
 * Read data from a given address
 */
byte Read670( byte addr )
{
    Write( addr, 2, pin_RAddr );
    
    // cycle the pin to initiate the read
    digitalWrite( pin_RE, LOW );
    delay(1);
    byte ret = Read( 4, pin_RData );
    digitalWrite( pin_RE, HIGH );
    
    return ret;
}

bool Check670(byte addr, byte expected)
{
    byte actual = Read670(addr);
    if (actual == expected) {
        DBG(".");
        return true;
    }

    DBG("\nError at ");   DBGHEX(addr);
    DBG("expected ");  DBGHEX(expected);
    DBG("actual ");  DBGHEXLN(actual);
    //DBGPAUSE();
    return false;
}

void setup() {
    // put your setup code here, to run once:
#ifdef _NANO
    Serial.begin(SERIAL_SPEED); 
    Serial.println( String(PRODUCT) + String(" ") + String(VERSION) );
#else
    SerialUSB.begin(SERIAL_SPEED); 
    while (!SerialUSB) {
        ; // wait for serial port to connect. Needed for native USB port only
    }
    SerialUSB.println( String(PRODUCT) + String(" ") + String(VERSION) );
#endif

    digitalWrite( pin_WE, HIGH );
    pinMode( pin_WE, OUTPUT );
    pinMode( pin_WAddr[0], OUTPUT );
    pinMode( pin_WAddr[1], OUTPUT );

    digitalWrite( pin_RE, HIGH );
    pinMode( pin_RE, OUTPUT );
    pinMode( pin_RAddr[0], OUTPUT );
    pinMode( pin_RAddr[1], OUTPUT );

    //pinMode( pin_POWER, OUTPUT );
    //digitalWrite( pin_POWER, LOW );

    for( int i=0; i<4; i++ ){
        pinMode( pin_WData[i], OUTPUT );
        pinMode( pin_RData[i], INPUT );
    }
}

void loop() 
{
    int errors = 0;

    //Initial read of all addresses to see what is stored in the 670
    DBGLN("PHASE 0");
    
    for(int a=0; a<4; a++){
        byte data;
        data = Read670(a);
        DBG( "add : " );  DBG( a );
        DBG( " data : " );  DBGHEXLN( data );
    }
    DBGLN("==============================================================");
    DBGPAUSE();
#if 1
    DBGLN("PHASE 1");
    // Write and check 4 different values in 4 addresses. Total 8 checks for phase 1
    const byte patterns[4] = { 0x1, 0x2, 0x4, 0x8 };
    for (byte addr = 0; addr < 4; ++addr) {
        Write670(addr, patterns[addr]);
    }
    for (byte addr = 0; addr < 4; ++addr) {
        if (!Check670(addr, patterns[addr])) {
            ++errors;
        }
    }
#endif
    DBGLN("\nPHASE 2");
    // Write and check all 16 values in all 4 addresses. Total 64 checks for phase 2
    for (byte addr = 0; addr < 4; ++addr) {
        for (byte data = 0; data < 16; ++data) {
            Write670(addr, data);
            if (!Check670(addr, data)) {
                ++errors;
            }
        }
    }
    DBG("\nErrors: ");  DBGLN(errors);
    DBGLN("==============================================================");
    DBGLN(errors == 0 ? "PASS" : "FAIL");
    DBGPAUSE();
}
