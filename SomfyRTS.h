#ifndef SOMFY_RTS_H
#define SOMFY_RTS_H

#include <Arduino.h>

// ─── Commandes Somfy RTS ─────────────────────────────────────────
#define CMD_MY      0x1   // Stop / Position intermédiaire
#define CMD_UP      0x2   // Monter / Ouvrir
#define CMD_DOWN    0x4   // Descendre / Fermer
#define CMD_PROG    0x8   // Programmation (appairage)

// ─── Constantes du protocole ─────────────────────────────────────
#define FRAME_SIZE       7     // 56 bits = 7 octets
#define WAKEUP_PULSES    4     // Nombre de pulses de réveil
#define WAKEUP_ON_US     9415  // Durée ON du pulse de réveil (µs)
#define WAKEUP_OFF_US    89565 // Durée OFF du pulse de réveil (µs)
#define HALF_BIT_US      640   // Durée d'un demi-bit Manchester (µs)
#define INTER_FRAME_US   30415 // Pause entre répétitions (µs)
#define FRAME_REPEATS    3     // Nombre de répétitions de la trame

// ─── Debug ───────────────────────────────────────────────────────
// Décommenter pour activer le debug des trames sur Serial
//#define SOMFY_DEBUG

// ─── Classe SomfyRTS ─────────────────────────────────────────────
class SomfyRTS {
public:
    /**
     * Constructeur
     * @param remoteAddress  Adresse unique de la télécommande (16 bits)
     * @param rollingCode    Code tournant initial (16 bits, ≥ 1)
     * @param csPin          Pin CSN (Chip Select) du CC1101
     */
    SomfyRTS(uint16_t remoteAddress, uint16_t rollingCode = 1, uint8_t csPin = 5);

    /**
     * Construit et transmet une commande Somfy RTS
     * @param command  Une des commandes : CMD_MY, CMD_UP, CMD_DOWN, CMD_PROG
     */
    void sendCommand(uint8_t command);

    /**
     * Remplit un buffer avec la dernière trame émise (7 octets)
     * Utile pour l'affichage debug sur l'interface web
     */
    void getLastFrame(uint8_t *buffer) const;
    
    /**
     * Remplit un buffer avec la dernière trame CLAIRE (avant obfuscation)
     */
    void getLastClearFrame(uint8_t *buffer) const;

    /**
     * Change l'adresse de la télécommande
     */
    void setAddress(uint16_t address);

    /**
     * Change le code tournant
     */
    void setRollingCode(uint16_t code);

    /**
     * Retourne le code tournant actuel
     */
    uint16_t getRollingCode() const;

    /**
     * Retourne l'adresse de la télécommande
     */
    uint16_t getAddress() const;

private:
    uint16_t _remoteAddress;
    uint16_t _rollingCode;
    uint8_t  _csPin;
    uint8_t  _lastFrame[7]; // Dernière trame émise (pour debug)
    uint8_t  _lastClearFrame[7]; // Trame claire avant obfuscation

    /**
     * Construit la trame de 7 octets
     */
    void buildFrame(uint8_t *frame, uint8_t command);

    /**
     * Calcule le checksum (XOR des nibbles)
     */
    uint8_t checksum(const uint8_t *frame) const;

    /**
     * Émet un bit en modulation OOK via le CC1101
     */
    void sendBit(bool bit);

    /**
     * Émet la séquence de réveil
     */
    void sendWakeup();

    /**
     * Active/désactive la porteuse sur le CC1101
     * Utilise le SPI direct pour écrire dans la PATABLE du CC1101
     */
    void setCarrier(bool on);
};

#endif // SOMFY_RTS_H
