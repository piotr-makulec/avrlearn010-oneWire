// Piotr Makulec, 2026
// OneWire temperature sensor readout and display
// Written for and tested on Arduino (ATmega328p).

#include <avr/io.h>
#include <avr/interrupt.h>
#include <util/delay.h>

#include "lcd_display.h"
#include "ds18x20.h"

void display_temp(uint8_t x);

// how many sensors are there on the bus
uint8_t sensors_cnt;
// 1s timer tick flag
volatile uint8_t s1_flag;
// seconds counter 0-59
volatile uint8_t seconds_cnt;

uint8_t subzero, cel, cel_fract_bits;

int main(void) {

  /* Timer0A setup */
  // CTC mode
  TCCR0A |= (1 << WGM01);
  // prescaler == 1024
  TCCR0B |= (1 << CS02) | (1 << CS00);
  // divide by 108
  OCR0A = 107;
  // enable Compare Match
  TIMSK0 |= (1 << OCIE0A);

  /* LCD initialization */
  lcd_init();

  /* check the number of sensors */
  sensors_cnt = search_sensors();

  /* measure the temperature from all sensors, assume external power */
  DS18X20_start_meas(DS18X20_POWER_EXTERN, NULL);

  /* wait for the sensors to finish converting */
  _delay_ms(750);

  /* read the value from the first sensor, if exists */
  if (DS18X20_read_meas(gSensorIDs[0], &subzero, &cel, &cel_fract_bits) == DS18X20_OK)
    display_temp(0);
  else {
    lcd_locate(1, 0);
    lcd_str(" no dev ");
  }

  /* read the value from the second sensor, if exists */
  if (DS18X20_read_meas(gSensorIDs[1], &subzero, &cel, &cel_fract_bits) == DS18X20_OK)
    display_temp(8);
  else {
    lcd_locate(1, 8);
    lcd_str(" no dev ");
  }

  sei();

  lcd_locate(0, 1);
  lcd_str_P(PSTR("T1"));
  lcd_locate(0, 9);
  lcd_str_P(PSTR("T2"));

  while (1) {
    if (s1_flag) {
      /* every three second either: */
      // search for new sensors,
      if ((seconds_cnt % 3) == 0) sensors_cnt = search_sensors();
      // read the measurements,
      if ((seconds_cnt % 3) == 1) DS18X20_start_meas(DS18X20_POWER_EXTERN, NULL);
      // or display the measurements
      if ((seconds_cnt % 3) == 2) {
        if (DS18X20_read_meas(gSensorIDs[0], &subzero, &cel, &cel_fract_bits) == DS18X20_OK)
          display_temp(0);
        else {
          lcd_locate(1, 0);
          lcd_str(" no dev ");
        }

        /* read the value from the second sensor, if exists */
        if (DS18X20_read_meas(gSensorIDs[1], &subzero, &cel, &cel_fract_bits) == DS18X20_OK)
          display_temp(8);
        else {
          lcd_locate(1, 8);
          lcd_str(" no dev ");
        }
      }
      s1_flag = 0;
    }
  }
}

/* display the measured temperature on the LCD screen */
void display_temp(uint8_t x) {
  lcd_locate(1, x);
  if(subzero) lcd_str("-");
  else lcd_str(" ");
  lcd_int(cel);
  lcd_str(".");
  lcd_int(cel_fract_bits);
  lcd_str(" C ");
}

/* Timer0 interrupt service */
ISR(TIMER0_COMPA_vect) {
  static uint8_t cnt = 0;
  // if a second has passed
  if(++cnt > 99) {
    s1_flag = 1;
    seconds_cnt++;
    if (seconds_cnt > 59) seconds_cnt = 0;
    cnt = 0;
  }
}
