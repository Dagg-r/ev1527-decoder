// ============================================================
// SINGLE-CODE LEARN + MATCH TEST FIRMWARE
//
// Behavior:
//   - LEARN_BTN NOT held, no code learned yet -> LED OFF, dead.
//   - LEARN_BTN held -> LED steady ON (learn-mode indicator).
//   - LEARN_BTN held + first confirmed RF frame arrives ->
//         that code is stored as "the" learned code,
//         LED blinks whenever this learnt code is detected
//         in learn-mode (keeps blinking on every repeat
//         detection, does not lock/ignore after the first).
//   - LEARN_BTN released, code learned ->
//         LED OFF by default; turns ON during learn-mode and
//         flashes whenever the learnt code is detected.
// ============================================================

#include "SYSCFG.h"

#define _XTAL_FREQ  4000000UL

#define RX_PIN      PORTAbits.PA6
#define LEARN_BTN   PORTCbits.PC4
#define LED_PIN     PORTCbits.PC3

#define SYNC_MIN_TICKS   3000
#define SYNC_MAX_TICKS   40000

volatile unsigned char frameReady        = 0;
volatile unsigned char frameCode[3]      = {0, 0, 0};
volatile unsigned char bitIndex          = 0;
volatile unsigned char frameInProgress   = 0;
volatile unsigned char waitingForLowEdge = 0;
volatile unsigned int  lastEdgeTime      = 0;
volatile unsigned int  lastHighDuration  = 0;

volatile unsigned char candidateCode[3] = {0, 0, 0};
volatile unsigned char candidateValid   = 0;

unsigned char learnedCode[3] = {0, 0, 0};
unsigned char haveLearnedCode = 0;

unsigned char codesMatch(unsigned char *a, unsigned char *b)
{
    return (a[0] == b[0] && a[1] == b[1] && a[2] == b[2]);
}

void blinkLED(unsigned char times)
{
    unsigned char i;
    for(i = 0; i < times; i++)
    {
        LED_PIN = 1;
        __delay_ms(150);
        LED_PIN = 0;
        __delay_ms(150);
    }
}

void interrupt isr(void)
{
    if(INTCONbits.PAIF)
    {
        unsigned int now;
        unsigned int elapsed;
        unsigned char level;

        TMR1ON = 0;
        now = ((unsigned int)TMR1H << 8) | TMR1L;
        TMR1ON = 1;

        elapsed = now - lastEdgeTime;
        lastEdgeTime = now;

        level = RX_PIN;

        if(level == 0)
        {
            lastHighDuration = elapsed;
            waitingForLowEdge = 1;
        }
        else
        {
            if(elapsed >= SYNC_MIN_TICKS && elapsed <= SYNC_MAX_TICKS)
            {
                frameCode[0] = 0;
                frameCode[1] = 0;
                frameCode[2] = 0;
                bitIndex = 0;
                frameInProgress = 1;
                waitingForLowEdge = 0;
            }
            else if(elapsed > SYNC_MAX_TICKS)
            {
                frameInProgress = 0;
                waitingForLowEdge = 0;
                candidateValid = 0;
            }
            else if(frameInProgress && waitingForLowEdge)
            {
                frameCode[bitIndex / 8] <<= 1;
                if(lastHighDuration > elapsed)
                {
                    frameCode[bitIndex / 8] |= 1;
                }
                bitIndex++;

                if(bitIndex == 24)
                {
                    if(candidateValid && codesMatch((unsigned char*)frameCode, (unsigned char*)candidateCode))
                    {
                        frameReady = 1;
                        candidateValid = 0;
                    }
                    else
                    {
                        candidateCode[0] = frameCode[0];
                        candidateCode[1] = frameCode[1];
                        candidateCode[2] = frameCode[2];
                        candidateValid = 1;
                    }
                    frameInProgress = 0;
                }
                waitingForLowEdge = 0;
            }
        }

        (void)PORTA;
        INTCONbits.PAIF = 0;
    }
}

void main(void)
{
    unsigned char rxCode[3];

    ANSEL  = 0x00;
    CMCON0 = 0x07;
    TRISA  = 0xFF;
    TRISC  = 0b00110100;

    WPUC = 0x10;    // enable weak pull-up on PC4 (bit 4) so LEARN_BTN reads
                    // a defined HIGH when the button is not pressed, instead
                    // of floating

    IOCA = 0x00;
    IOCA |= 0x40;
    (void)PORTA;
    INTCONbits.PAIF = 0;
    INTCONbits.PAIE = 1;

    T1CON = 0x01;
    TMR1H = 0;
    TMR1L = 0;
    lastEdgeTime = 0;

    INTCONbits.GIE = 1;

    __delay_ms(100);
    INTCONbits.PAIF = 0;

    LED_PIN = 0;

    while(1)
    {
        if(LEARN_BTN == 0)
        {
            // ---- Learn mode ----
            LED_PIN = 1;   // steady ON while learn button is held, so the
                           // learn-mode boundary is visually unambiguous

            if(frameReady)
            {
                INTCONbits.GIE = 0;
                rxCode[0] = frameCode[0];
                rxCode[1] = frameCode[1];
                rxCode[2] = frameCode[2];
                frameReady = 0;
                INTCONbits.GIE = 1;

                if(!haveLearnedCode)
                {
                    // First capture in learn mode -> store it as the learned code.
                    learnedCode[0] = rxCode[0];
                    learnedCode[1] = rxCode[1];
                    learnedCode[2] = rxCode[2];
                    haveLearnedCode = 1;
                    blinkLED(1);           // confirm: this code is now learned
                    LED_PIN = 1;           // restore steady-on learn-mode indicator
                }
                else if(codesMatch(rxCode, learnedCode))
                {
                    // The already-learned remote was detected again ->
                    // blink to confirm recognition, keep learn-mode LED on after.
                    blinkLED(1);
                    LED_PIN = 1;
                }
                // else: some other remote's code seen during learn mode ->
                // silently ignored, does not overwrite the learned code.
            }
        }
        else
        {
            // ---- Normal operation ----
            LED_PIN = 0;   // dead by default; only flashes on the learned code below
            
            if(frameReady)
            {
                // No code learned yet -> discard any capture, stay dead
                INTCONbits.GIE = 0;
                frameReady = 0;
                INTCONbits.GIE = 1;
            }
        }
    }
}
