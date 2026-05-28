#include "SomfyRTS.h"
#include <SPI.h>
#include <ELECHOUSE_CC1101_SRC_DRV.h>

// ─── Constructeur ─────────────────────────────────────────────────
SomfyRTS::SomfyRTS(uint16_t remoteAddress, uint16_t rollingCode, uint8_t csPin) {
    _remoteAddress = remoteAddress;
    _rollingCode = rollingCode;
    _csPin = csPin;
    pinMode(_csPin, OUTPUT);
    digitalWrite(_csPin, HIGH);
}

// ─── Changement de code tournant ─────────────────────────────────
void SomfyRTS::setRollingCode(uint16_t code) {
    _rollingCode = code;
}

uint16_t SomfyRTS::getRollingCode() const {
    return _rollingCode;
}

// ─── Changement d'adresse ────────────────────────────────────────
void SomfyRTS::setAddress(uint16_t address) {
    _remoteAddress = address;
}

uint16_t SomfyRTS::getAddress() const {
    return _remoteAddress;
}


// ─── Calcul du checksum (nibble XOR) ─────────────────────────────
uint8_t SomfyRTS::checksum(const uint8_t *frame) const {
    // Checksum Nickduino : XOR de tous les nibbles
    uint8_t chk = 0;
    for (uint8_t i = 0; i < FRAME_SIZE; i++) {
        chk ^= frame[i] ^ (frame[i] >> 4);
    }
    return chk & 0x0F;
}

// ─── Construction de la trame ────────────────────────────────────
// Format Nickduino/Somfy RTS (7 octets / 56 bits) - format validé
//
//   [0] Clé : 0xA7 (fixe)
//   [1] Commande (nibble haut) | Checksum (nibble bas)
//   [2] rollingCode (poids fort)
//   [3] rollingCode (poids faible)
//   [4] Adresse (octet 0)
//   [5] Adresse (octet 1)
//   [6] Adresse (octet 2)
//
//   Puis : XOR obfuscation frame[i] ^= frame[i-1] (i=1..6)
//
void SomfyRTS::buildFrame(uint8_t *frame, uint8_t command) {
    frame[0] = 0xA7;                                      // Clé de chiffrement fixe
    frame[1] = command << 4;                              // Commande en nibble haut
    frame[2] = (_rollingCode >> 8) & 0xFF;                // Rolling code big-endian haut
    frame[3] = _rollingCode & 0xFF;                       // Rolling code big-endian bas
    frame[4] = 0x00;                                      // Adresse octet 0 (MSB)
    frame[5] = (_remoteAddress >> 8) & 0xFF;              // Adresse octet 1
    frame[6] = _remoteAddress & 0xFF;                     // Adresse octet 2 (LSB)

    // Checksum 4 bits dans le nibble bas de frame[1]
    frame[1] |= checksum(frame);

    // Sauvegarder la trame claire pour debug (avant obfuscation)
    uint8_t clearFrame[7];
    memcpy(clearFrame, frame, FRAME_SIZE);
    memcpy(_lastClearFrame, clearFrame, FRAME_SIZE);

    // XOR obfuscation : chaque octet est XORé avec le précédent
    for (uint8_t i = 1; i < FRAME_SIZE; i++) {
        frame[i] ^= frame[i-1];
    }

    // Sauvegarder la trame obfusquée (celle réellement émise)
    memcpy(_lastFrame, frame, FRAME_SIZE);
}

// ─── Contrôle de la porteuse CC1101 ─────────────────────────────
void SomfyRTS::setCarrier(bool on) {
    // Stratégie : on passe en IDLE, on écrit la PATABLE, puis on entre
    // en TX si nécessaire. Écrire PATABLE en IDLE est autorisé par la
    // datasheet, contrairement à l'écriture pendant le mode TX.
    uint8_t patable[8] = {0xC0, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00};
    if (!on) patable[0] = 0x00;

    ELECHOUSE_cc1101.setSidle();                        // IDLE (synthétiseur off)
    ELECHOUSE_cc1101.SpiWriteBurstReg(0x3E, patable, 8); // PATABLE en IDLE
    if (on) {
        ELECHOUSE_cc1101.SetTx();                       // TX → carrier ON
    }
}

// ─── Envoi d'un bit en Manchester ────────────────────────────────
void SomfyRTS::sendBit(bool bit) {
    // Manchester encoding :
    //   Bit '0' = 640 µs ON  → 640 µs OFF
    //   Bit '1' = 640 µs OFF → 640 µs ON
    if (bit) {
        setCarrier(false);
        delayMicroseconds(HALF_BIT_US);
        setCarrier(true);
        delayMicroseconds(HALF_BIT_US);
    } else {
        setCarrier(true);
        delayMicroseconds(HALF_BIT_US);
        setCarrier(false);
        delayMicroseconds(HALF_BIT_US);
    }
}

// ─── Séquence de réveil ──────────────────────────────────────────
void SomfyRTS::sendWakeup() {
    for (uint8_t i = 0; i < WAKEUP_PULSES; i++) {
        setCarrier(true);
        delayMicroseconds(WAKEUP_ON_US);
        setCarrier(false);
        delayMicroseconds(WAKEUP_OFF_US);
    }
}

// ─── Envoi d'une commande complète ───────────────────────────────
void SomfyRTS::sendCommand(uint8_t command) {
    uint8_t frame[FRAME_SIZE];

    // Construire la trame
    buildFrame(frame, command);

    // Sauvegarder pour debug (accessible via getLastFrame)
    memcpy(_lastFrame, frame, FRAME_SIZE);

    // La première setCarrier(true) dans sendWakeup() entrera en TX
    sendWakeup();

    // Envoyer la trame FRAME_REPEATS fois
    for (uint8_t rep = 0; rep < FRAME_REPEATS; rep++) {
        
        // Envoyer les 56 bits de la trame
        for (uint8_t byteIdx = 0; byteIdx < FRAME_SIZE; byteIdx++) {
            for (int8_t bitIdx = 7; bitIdx >= 0; bitIdx--) {
                bool bit = (frame[byteIdx] >> bitIdx) & 1;
                sendBit(bit);
            }
        }

        // Pause entre les répétitions (sauf après la dernière)
        if (rep < FRAME_REPEATS - 1) {
            setCarrier(false);
            delayMicroseconds(INTER_FRAME_US);
        }
    }

    // Désactiver la porteuse
    setCarrier(false);

    // Remettre le CC1101 en mode réception (ou veille)
    ELECHOUSE_cc1101.SetRx();

    // Incrémenter le code tournant
    _rollingCode++;
}

// ─── Copie de la dernière trame ──────────────────────────────────
void SomfyRTS::getLastFrame(uint8_t *buffer) const {
    memcpy(buffer, _lastFrame, FRAME_SIZE);
}

void SomfyRTS::getLastClearFrame(uint8_t *buffer) const {
    memcpy(buffer, _lastClearFrame, FRAME_SIZE);
}
