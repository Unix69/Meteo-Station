
// **************************** Licenza GPL ****************************
/*
GNU GENERAL PUBLIC LICENSE
Version 3, 29 June 2007
Copyright (C) 2025 [Tuo Nome o Nome della Tua Organizzazione]
Everyone is permitted to copy and distribute verbatim copies of this license document, but changing it is not allowed.

Preamble
========
The GNU General Public License is a free, copyleft license for software and other kinds of works.

The licenses for most software and other practical works are designed to take away your freedom to share and change the works. By contrast, the GNU General Public License is intended to guarantee your freedom to share and change all versions of a program--to make sure it remains free software for all its users. We, the Free Software Foundation, use the GNU General Public License for most of our software; it applies also to any other work released this way by its authors. You can apply it to your programs, too.

For full details of this license, see: https://www.gnu.org/licenses/gpl-3.0.html

Terms and Conditions
====================

0. Definitions.

"This License" refers to version 3 of the GNU General Public License.

"The Program" refers to any copyrightable work licensed under this License. Each licensee is addressed as "you". "Licensees" and "recipients" may be individuals or organizations.

1. Source Code.

The "source code" for a work means the preferred form of the work for making modifications to it.

2. Basic Permissions.

All rights granted under this License are granted for the term of copyright on the Program, and are irrevocable provided the stated conditions are met.

You may copy, modify, and distribute the Program, provided you meet the following conditions:
  a. Ensure all copies include this license and the copyright notice.
  b. Clearly state the changes made to the Program, if any.

3. No Warranty.

This Program is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.

For the complete license text, visit the [GNU GPL website](https://www.gnu.org/licenses/gpl-3.0.html).

To include this license in your source files, add the following notice:

```c
/*
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <https://www.gnu.org/licenses/>.
 */

// **************************** Librerie Statiche ****************************
#include <stdint.h>         // Include il supporto per i tipi di dati con larghezza definita (es. uint8_t, uint16_t).
#include <avr/interrupt.h>  // Include le definizioni per la gestione delle interruzioni nei microcontrollori AVR.
#include <avr/io.h>         // Include le definizioni per accedere ai registri hardware specifici dell'architettura AVR.
#include <util/delay.h>     // Include funzioni per introdurre ritardi precisi basati su cicli di clock, come _delay_ms().


// **************************** Macro ****************************
#define LEN(array) (sizeof(array) / sizeof(array[0])) //Per calcolare la lunghezza di un array


// **************************** Strutture ****************************
typedef enum { _INPUT, _OUTPUT, _INPUT_PULLUP } io_mode; //modalita' di impostazione dei pin
typedef enum { ALL, TEMP, HUM, UTEMP } view_mode; //modalita' di visualizzazione delle grandezze sul display
typedef enum { TEMPERATURE, HUMIDITY, UTEMPERATURE } measure; //grandezza da visualizzare in modalita' alternata sul display


// **************************** Pin e Costanti ****************************

// Pin definiti per il sensore DHT11
#define DHT 15

// Pin definiti per il pulsante
#define BTN 14

// Pin definiti per i digit
#define D1 3
#define D2 4
#define D3 5
#define D4 6

// Costanti definite per i digit
#define NDIGIT 4
#define DPDIGIT 1

// Pin definiti per i segmenti del display
#define SEG_A 13
#define SEG_B 12
#define SEG_C 11
#define SEG_D 10
#define SEG_E 9
#define SEG_F 8
#define SEG_G 7
#define SEG_DP 2
#define NSEG 7

// Costanti definite per l'ADC
#define ADC_TEMP_CH 8  // Il canale 8 per la lettura del sensore di temperatura interno


// Costanti definite per la Serial Com
#define SERIAL_COM_ENABLED 1  // Abilitazione ad usare la Serial Com

// **************************** Definizione Variabili Globali ****************************

//Variabili definite per il display a 7 segmenti
int digitpins[] = {D1, D2, D3, D4};
int segmentpins[] = {SEG_A, SEG_B, SEG_C, SEG_D, SEG_E, SEG_F, SEG_G, SEG_DP};

// Codifica dei numeri 0-9 per il display a 7 segmenti
const char *digits[] = {
    "11111100", // 0
    "01100000", // 1
    "11011010", // 2
    "11110010", // 3
    "01100110", // 4
    "10110110", // 5
    "10111110", // 6
    "11100000", // 7
    "11111110", // 8
    "11110110"  // 9
};

//Variabili definite per il pulsante
volatile int buttonState = 0;

// Stato del pulsante (toggles HIGH/LOW)
volatile int lastButtonState = HIGH;  // Ultimo stato fisico del pulsante
volatile unsigned long lastDebounceTime = 0; // Tempo dell'ultima modifica
const unsigned long debounceDelay = 50;      // Ritardo per il debouncing


//Variabili definite per la modalita' di visualizzazione
volatile view_mode viewMode = ALL;       // Modalita' di visualizzazione (inizialmente 0)
volatile measure selectedMeasure = TEMPERATURE; //Variabile per tenere traccia della grandezza da visualizzare in condizione di visualizzazione alternata

// Variabili definite per il multiplexing dei digit
volatile int currentDigit = 0;        // Digit attualmente attivo
volatile int displaydigits[4] = {0}; // Valori da visualizzare su ogni digit
volatile int decimalDigit = -1;  // Posizione del punto decimale (-1 per nessuno)


volatile float temperature = 0.0;  //Variabile per tenere traccia della temperatura
volatile float humidity = 0.0;  //Variabile per tenere traccia dell'umidita'
volatile float internalTemperature = 0.0; //Variabile per tenere traccia della temperatura interna del microcontrollore


// **************************** Definizione Funzioni ****************************

void _pinMode(uint8_t pin, io_mode mode);
void _digitalWrite(uint8_t pin, uint8_t value);
uint8_t _digitalRead(uint8_t pin);
uint16_t _analogRead(uint8_t pin);

void wokwi_timer_setup();
void wokwi_interrupt_setup();

void wokwi_button_isr();
void wokwi_button_setup();

void wokwi_display_segment_setup();
void wokwi_display_segment_clear();
void wokwi_display_segment_set_digit(int digit, int value, int showDecimal);
void wokwi_display_segment_set_number(float number);
void wokwi_display_segment_isr();

float wokwi_select_measure();
void wokwi_display_measure();

void wokwi_adc_setup();
float wokwi_adc_get_temperature();

void wokwi_dht_setup();
int wokwi_dht_check_response();
void wokwi_dht_start();
void wokwi_dht_wait_for_response();
int wokwi_dht_read_bit();
void wokwi_dht_read_bits(uint8_t *bits, uint8_t nbits);
void wokwi_dht_read_data(uint8_t *bits, uint8_t *data, uint8_t nbytes);
int wokwi_dht_check_data(uint8_t *data, float* temperature, float* humidity);

void wokwi_serial_setup();
void wokwi_serial_print_measures();
void wokwi_serial_print_s(char string[]);
void wokwi_serial_print_f(float number);
void wokwi_serial_print_line_s(char string[]);
void wokwi_serial_print_line_f(float number);

void do_job();



// **************************** Implementazione Funzioni ****************************

// Funzione per inizializzare l'ADC
void wokwi_adc_setup() {
    // Imposta la modalità di riferimento (Vref) su AVCC (5V) e l'ADC al canale 8 (sensore di temperatura)
    ADMUX = (1 << REFS0);  // Seleziona AVCC come riferimento
    ADCSRA |= (1 << ADEN);  // Abilita l'ADC
    ADCSRA |= (1 << ADPS2) | (1 << ADPS1);  // Imposta il prescaler dell'ADC per ottenere un ADC clock di 250 kHz
}

// Funzione per calcolare la temperatura in gradi Celsius
float wokwi_adc_get_temperature() {
  int raw_temp = 0; // Riferimento interno (1.1V su Arduino Uno)  
  float voltage = 0; // Tensione in Volt
  float temperature = 0; // Temperatura sensore interno

  // Leggi il valore del sensore di temperatura interna
  raw_temp = _analogRead(ADC_TEMP_CH); // Legge il riferimento interno (1.1V su Arduino Uno)
  
  // Calcola la temperatura in gradi Celsius
  voltage = raw_temp * (1.1 / 1023.0); // Conversione in tensione
  temperature = (voltage - 0.5) * 100.0; // Formula per il sensore interno
  
  return temperature;
}



// Funzione per impostare il pin come input, output, o con pull-up
void _pinMode(uint8_t pin, io_mode mode) {
    if (pin >= 0 && pin <= 19) { // Controlla che il pin sia valido
        volatile uint8_t *ddr, *port;
        uint8_t bit;

        // Determina il registro e il bit corrispondente al pin
        if (pin <= 7) { // Porta D, pin 0-7
            ddr = &DDRD;
            port = &PORTD;
            bit = pin;
        } else if (pin <= 13) { // Porta B, pin 8-13
            ddr = &DDRB;
            port = &PORTB;
            bit = pin - 8;
        } else { // Porta C, pin analogici A0-A5 (14-19)
            ddr = &DDRC;
            port = &PORTC;
            bit = pin - 14;
        }

        // Configura il pin in base alla modalità
        if (mode == _OUTPUT) {
            *ddr |= (1 << bit); // Configura come output, bit = 2  (ddr | 00000100) -> ddr con il bit numero 2 a 1
        } else if (mode == _INPUT) {
            *ddr &= ~(1 << bit); // Configura come input
        } else if (mode == _INPUT_PULLUP) {
            *ddr &= ~(1 << bit);    // Configura come input
            *port |= (1 << bit);    // Attiva il pull-up
        }
    }
}


// Funzione per scrivere sul pin (HIGH o LOW)
void _digitalWrite(uint8_t pin, uint8_t value) {
    if (pin >= 0 && pin <= 19) { // Controlla che il pin sia valido
        volatile uint8_t *port;
        uint8_t bit;

        // Determina il registro e il bit corrispondente al pin
        if (pin <= 7) { // Porta D, pin 0-7
            port = &PORTD;
            bit = pin;
        } else if (pin <= 13) { // Porta B, pin 8-13
            port = &PORTB;
            bit = pin - 8;
        } else { // Porta C, pin analogici A0-A5 (14-19)
            port = &PORTC;
            bit = pin - 14;
        }

        // Imposta o resetta il bit corrispondente
        if (value == 1) {
            *port |= (1 << bit); // HIGH
        } else {
            *port &= ~(1 << bit); // LOW
        }
    }
}


0 - 7     8 - 13     14 - 19

portd     portb       portc

0 - 7     0 - 7       0 - 7


// Funzione per leggere il pin (HIGH o LOW)
uint8_t _digitalRead(uint8_t pin) {
    if (pin >= 0 && pin <= 19) { // Controlla che il pin sia valido
        volatile uint8_t *port;
        uint8_t bit;

        // Determina il registro e il bit corrispondente al pin
        if (pin <= 7) { // Porta D, pin 0-7
            port = &PIND;
            bit = pin;
        } else if (pin <= 13) { // Porta B, pin 8-13
            port = &PINB;
            bit = pin - 8;
        } else { // Porta C, pin analogici A0-A5 (14-19)
            port = &PINC;
            bit = pin - 14;
        }

        // Restituisce lo stato del bit, bit check 
        return (*port & (1 << bit)) ? 1 : 0;
    }

    return 0; // Ritorna 0 se il pin non è valido
}




// Funzione per leggere il valore analogico dal pin selezionato
uint16_t _analogRead(uint8_t pin) {
    // Mappa i pin analogici A0-A5 a 0-5
    if (pin >= 14) {
        pin -= 14;
    }

    // Configura il registro ADMUX:
    // - Usa il riferimento di tensione AVCC (5V)
    // - Seleziona il canale ADC corrispondente al pin
    ADMUX = (1 << REFS0) | (pin & 0x07);  // (1 << REFS0) per abilitare il riferimento 5v utilizzando un bit ad 1 in posizione REFS0
                                          // (pin & 111) per abilitare il canale 8 dell'ADC


    // REFS0 = 3 1000 | (1000 & 0111) = 1000 | 0000 = 1000 



    // Configura il prescaler dell'ADC per ottenere un clock ADC di circa 125 kHz
    // Prescaler = 128 con un clock di 16 MHz => 16 MHz / 128 = 125 kHz
    ADCSRA |= (1 << ADPS2) | (1 << ADPS1) | (1 << ADPS0);

    // Abilita l'ADC
    ADCSRA |= (1 << ADEN);

    // Avvia una conversione analogica
    ADCSRA |= (1 << ADSC);

    // Aspetta che la conversione sia completata (il bit ADSC si resetta automaticamente)
    while (ADCSRA & (1 << ADSC));

    // Leggi il valore ADC (10 bit)
    return ADC;
}




// Effettua il setup del timer
void wokwi_timer_setup() {
  // Configura il Timer1 per generare un interrupt ogni 1ms
  TCCR1A = 0;                       // Modalità normale
  TCCR1B = (1 << WGM12) | (1 << CS11); // Modalità CTC, prescaler 8
  OCR1A = 1999;                     // Confronto per 1ms
}


// Effettua il setup degli interrupt
void wokwi_interrupt_setup(){
  TIMSK1 = (1 << OCIE1A);           // Abilita l'interrupt Compare A
  sei();                            // Abilita gli interrupt globali
}

// ISR per la gestione dello stato indicato dal pulsante
void wokwi_button_isr() {
  int reading = _digitalRead(BTN);

  // Se lo stato del pulsante è cambiato
  if (reading != lastButtonState) {
    lastDebounceTime = millis();  // Resetta il timer per il debouncing
  }

  // Se abbastanza tempo è passato dal cambiamento di stato
  if ((millis() - lastDebounceTime) > debounceDelay) {
    // Se lo stato del pulsante è cambiato e stabilizzato
    if (reading != buttonState) {
      buttonState = reading;
      // Se il pulsante è stato premuto (LOW)
      if (buttonState == LOW) {
        viewMode = (viewMode + 1) % 4;  // Cambia il valore di buttonState (0-3)
        // Cambia il valore del buttonState (ad esempio, 0-3 per un display)
        wokwi_display_measure();
      }
    }
  }

  // Salva l'ultimo stato del pulsante per il prossimo ciclo
  lastButtonState = reading;

}

// Effettua il setup del pin collegato al pulsante
void wokwi_button_setup() {
  _pinMode(BTN, INPUT_PULLUP);
}

void wokwi_display_segment_setup() {
  
  // Configura i pin dei digit come output
  for (int i = 0; i < LEN(digitpins); i++) {
    _pinMode(digitpins[i], OUTPUT);
    _digitalWrite(digitpins[i], HIGH); // Disattiva i digit
  }

  // Configura i pin dei segmenti come output
  for (int i = 0; i < LEN(segmentpins); i++) {
    _pinMode(segmentpins[i], OUTPUT);
    _digitalWrite(segmentpins[i], LOW); // Spegne i segmenti
  }

  // Imposta i valori iniziali da visualizzare
  displaydigits[0] = 1;
  displaydigits[1] = 1;
  displaydigits[2] = 1;
  displaydigits[3] = 1;

}

// Cancella il contenuto del display, per effettuare un refresh
void wokwi_display_segment_clear() {
    // Spegne tutti i digit e segmenti
    for (int i = 0; i < LEN(digitpins); i++) {
        _digitalWrite(digitpins[i], HIGH);
    }
    for (int i = 0; i < LEN(segmentpins); i++) {
        _digitalWrite(segmentpins[i], LOW);
    }
}

// Visualizza un singolo digit
void wokwi_display_segment_set_digit(int digit, int value, int showDecimal) {
    // Spegne tutti i digit
    for (int i = 0; i < NDIGIT; i++) {
        _digitalWrite(digitpins[i], HIGH);
    }

    // Accende i segmenti per il valore richiesto
    for (int i = 0; i < 7; i++) {
        if (digits[value][i] == '1') {
            _digitalWrite(segmentpins[i], HIGH);
        } else {
            _digitalWrite(segmentpins[i], LOW);
        }
    }

    // Gestione del punto decimale
    _digitalWrite(segmentpins[7], showDecimal ? HIGH : LOW);

    // Accende il digit selezionato
    _digitalWrite(digitpins[digit], LOW);
}

// Divide il numero nei suoi digit componenti
void wokwi_display_segment_set_number(float number) {
    int integerPart = (int)number;  // Parte intera
    int fractionalPart = (int)((number - integerPart) * 100 + 0.5);  // Due cifre decimali con arrotondamento

    // Se la parte frazionaria è negativa, la rendiamo positiva
    if (fractionalPart < 0) {
        fractionalPart = -fractionalPart;
    }

    // Imposta i digit
    displaydigits[3] = fractionalPart % 10;             // Seconda cifra decimale
    displaydigits[2] = (fractionalPart / 10) % 10;      // Prima cifra decimale
    displaydigits[1] = integerPart % 10;               // Unità
    displaydigits[0] = (integerPart / 10) % 10;        // Decine

}

// ISR di aggiornamento del display
void wokwi_display_segment_isr() {
    wokwi_display_segment_clear();
    wokwi_display_segment_set_digit(currentDigit, displaydigits[currentDigit], currentDigit == DPDIGIT);
    currentDigit = (currentDigit + 1) % NDIGIT;
}


void wokwi_dht_setup(){
  _pinMode(DHT, OUTPUT);    
}

// Funzione per verificare la risposta del sensore
int wokwi_dht_check_response() {
    unsigned long timeout = micros();  // Prendi il tempo corrente
    while (_digitalRead(DHT) == HIGH) {  // Aspetta che il pin diventi LOW
        if (micros() - timeout > 1000) {  // Timeout dopo 1 ms
            return 0;  // Se il pin non diventa LOW, timeout
        }
    }

    timeout = micros();
    while (_digitalRead(DHT) == LOW) {  // Aspetta che il pin diventi HIGH
        if (micros() - timeout > 1000) {  // Timeout dopo 1 ms
            return 0;  // Se il pin non diventa HIGH, timeout
        }
    }

    // Se il pin diventa LOW, poi HIGH correttamente, la risposta del sensore è valida
    return 1;
}


void wokwi_dht_wait_for_response() {
  while (_digitalRead(DHT) == LOW);  // Aspetta il segnale HIGH
  while (_digitalRead(DHT) == HIGH); // Aspetta che torni LOW
}



int wokwi_dht_read_bit() {
  unsigned long timeout = 0;
  unsigned long duration = 0;
  
  // Aspetta l'inizio del bit (LOW)
  while (_digitalRead(DHT) == LOW);

  timeout = micros(); // Ri-prendi il tempo corrente

  // Aspetta il segnale HIGH
  while (_digitalRead(DHT) == HIGH);

  duration = micros() - timeout;

  // Determina il valore del bit in base alla durata
  return (duration > 50) ? 1 : 0;
}



void wokwi_dht_read_bits(uint8_t *bits, uint8_t nbits) {
  int i=0;
  for(i=0; i < nbits; i++){
    bits[i] = wokwi_dht_read_bit();
  }
}

void wokwi_dht_read_data(uint8_t *bits, uint8_t *data, uint8_t nbytes) {
  int i = 0;
  int byteIndex = 0;          // Determina il byte di destinazione (da 0 a 4)
  int bitPosition = 0;  // Posizione del bit nel byte (da MSB a LSB)

  for(i = 0; i < nbytes * 8; i++) {
    byteIndex = i / 8;          // Determina il byte di destinazione (da 0 a 4)
    bitPosition = 7 - (i % 8);  // Posizione del bit nel byte (da MSB a LSB)

    // Imposta il bit corrispondente nel byte
    if (bits[i] == 1) {
      data[byteIndex] |= (1 << bitPosition);
    }
  }
}

int wokwi_dht_check_data(uint8_t *data, float* temperature, float* humidity) {
  
  if(((data[0] + data[1] + data[2] + data[3]) & 0xFF) == data[4]){
    if((data[0] + data[1] + data[2] + data[3]) != 0){
      *humidity = data[0] + (data[1] / 10.0);
      *temperature = data[2] + (data[3] / 10.0);
      return 1;
    }
  }
  else{
    return 0;
  }
}

// Effettua la sequenza di start del sensore DHT
void wokwi_dht_start() {
  // Impostazione pin del DHT11
  _pinMode(DHT, INPUT); // Impostiamo il pin DHT come input, per leggerne lo stato Idle
  while(_digitalRead(DHT) == LOW); //Aspettiamo che il sensore sia in Idle, ovvero il pin DHT sia HIGH
  _pinMode(DHT, OUTPUT);      // Impostiamo il pin del sensore come uscita
  _digitalWrite(DHT, LOW);    // Impostiamo il pin su LOW per 18 ms
  _delay_ms(18);             // Aspettiamo per 20 ms
  _digitalWrite(DHT, HIGH);   // Passiamo a HIGH per far iniziare la lettura
  _delay_us(40);             // Aspettiamo altri 40 us
  _pinMode(DHT, INPUT);       // Impostiamo il pin come ingresso per ricevere la risposta

}

float wokwi_select_measure(){
  
  switch((selectedMeasure = (selectedMeasure + 1) % 3)){
    case TEMPERATURE:
      return temperature;
    case HUMIDITY:
      return humidity;
    case UTEMPERATURE:
      return internalTemperature;
    default:
      return temperature;
  }
}

void wokwi_display_measure(){
  
  wokwi_serial_print_s("view mode");

  switch(viewMode){
    case ALL:
      wokwi_serial_print_line_s(" -> ALL");
      wokwi_display_segment_set_number(wokwi_select_measure());
      break;
    case TEMP:
      wokwi_serial_print_line_s(" -> TEMPERATURE");
      wokwi_display_segment_set_number(temperature);
      break;
    case HUM:
      wokwi_serial_print_line_s(" -> HUMIDITY");
      wokwi_display_segment_set_number(humidity);
      break;
    case UTEMP:
      wokwi_serial_print_line_s(" -> INTERNAL TEMPERATURE");
      wokwi_display_segment_set_number(internalTemperature);
      break;
    default:
      wokwi_serial_print_line_s(" -> NO VIEW");
      wokwi_display_segment_set_number(temperature);  
  }
}

void wokwi_serial_setup(){
  #if SERIAL_COM_ENABLED
    Serial.begin(9600);
    Serial.println("Serial Communication initialized");
  #endif
}


//Funzione che stampa sulla command line una stringa, se la SERIAL COM e' abilitata
void wokwi_serial_print_s(char string[]){
  #if SERIAL_COM_ENABLED
    Serial.print(string);
  #endif
}

//Funzione che stampa sulla command line un numero in virgola mobile a singola precisione, se la SERIAL COM e' abilitata
void wokwi_serial_print_f(float number){
  #if SERIAL_COM_ENABLED
    Serial.print(number);
  #endif
}

//Funzione che stampa sulla command line una stringa con a capo, se la SERIAL COM e' abilitata
void wokwi_serial_print_line_s(char string[]){
  #if SERIAL_COM_ENABLED
    Serial.println(string);
  #endif
}

//Funzione che stampa sulla command line un numero in virgola mobile a singola precisione con a capo, se la SERIAL COM e' abilitata
void wokwi_serial_print_line_f(float number){
  #if SERIAL_COM_ENABLED  
    Serial.println(number);
  #endif
}

//Funzione che stampa sulla command line le misure ottenute dai sensori, se la SERIAL COM e' abilitata
void wokwi_serial_print_measures(){
  #if SERIAL_COM_ENABLED
    Serial.print("internal temperature = ");
    Serial.print(internalTemperature);
    Serial.println(" C");
    Serial.print("temperature = ");
    Serial.print(temperature);
    Serial.println(" C");
    Serial.print("humidity = ");
    Serial.print(humidity);
    Serial.println(" %");
  #endif
}


// **************************** Interrupt Service Routine ****************************

// ISR Timer1
ISR(TIMER1_COMPA_vect) {
  wokwi_button_isr(); // Polling del pulsante
  wokwi_display_segment_isr();  // Aggiornamento del display
}


// **************************** Core del Programma ****************************


//Funzione chiamata nella funzione loop() ogni 1000 ms, svolge task legati all'ADC, al DHT ed al Display
void do_job(){
  uint8_t bits[40]; // Array per memorizzare i 40 bit di dati
  uint8_t data[5] = {0, 0, 0, 0, 0};  // Array per memorizzare i 5 byte
  float new_temperature = 0.0;  //Variabile per memorizzare la nuova temperatura
  float new_humidity = 0.0;  //Variabile per memorizzare la nuova umidita'
  float new_internal_temperature = 0.0; //Variabile per memorizzare la nuova temperatura interna del microcontrollore
  uint8_t oldSREG = 0; // Tiene traccia dello stato attuale degli interrupt (registro SREG)
  
  oldSREG = SREG; // Salva lo stato attuale degli interrupt (registro SREG)
  cli(); // Disabilitazione degli interrupt per non interrompere la sincronizzazione del ciclo di lettura del sensore dht11   

  wokwi_dht_start(); // Sequenza di start del sensore dht11
  wokwi_dht_wait_for_response(); // Attesa dello start da parte del sensore dht11
  wokwi_dht_read_bits(bits, LEN(bits)); // Ciclo di lettura dei 40 bit del sensore dht11

  SREG = oldSREG; // Ripristina lo stato degli interrupt 


  // Lettura e confronto della nuova temperatura interna del microcontrollore con la temperatura interna attuale del microcontrollore
  if ((new_internal_temperature = wokwi_adc_get_temperature()) != internalTemperature){ //Se la temperatura interna misurata e' diversa
    internalTemperature = new_internal_temperature; // Aggiorno il valore in memoria
  }


  wokwi_dht_read_data(bits, data, LEN(data)); // Conversione dei bit (in byte) resituiti dal sensore dht11
  if(wokwi_dht_check_data(data, &new_temperature, &new_humidity)){ // Check dei byte resituiti dal sensore dht11
    if (new_temperature != temperature){ //Se la temperatura misurata e' diversa
      temperature = new_temperature; // Aggiornamento della temperatura
    }
    if(new_humidity != humidity){ //Se l'umidita' misurata e' diversa
      humidity = new_humidity; // Aggiornamento dell'umidita'
    }
  }

  wokwi_display_measure();
  wokwi_serial_print_measures();

}


// Effettua il setup di tutti i componenti hardware e software
void setup() {
  wokwi_serial_setup();
  wokwi_adc_setup();
  wokwi_dht_setup();
  wokwi_display_segment_setup();
  wokwi_button_setup();
  wokwi_timer_setup();
  wokwi_interrupt_setup();
}

// Effettua il loop secondo il clock di arduino
void loop() {

  static unsigned long int lastLoop = 0; //Variabile statica per ricordarsi del tempo di ultimo loop
  
  //Se e' passato alemeno un secondo dall'ultimo loop, allora esegui lavori ed aggiorna il tempo di ultimo loop
  while((millis() - lastLoop) >= 1000){ //Verifica del passaggio di almeno 1000 ms (1 sec) dall'ultimo loop
    do_job(); //Esegui lavori
    lastLoop = millis(); //Aggiorna il tempo in millisecondi dell'ultimo loop
  }
  
}





