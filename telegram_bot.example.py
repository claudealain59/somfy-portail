#!/usr/bin/env python3
"""
EXEMPLE - Bot Telegram pour contrôler le portail Somfy via ESPSomfy-RTS

Utilisation :
  1. Copier ce fichier vers telegram_bot.py
  2. Remplacer les valeurs de configuration ci-dessous
  3. Lancer : python3 telegram_bot.py

Sur Raspberry Pi, pour un démarrage automatique :
  sudo crontab -e
  Ajouter : @reboot sleep 30 && cd /home/pi/somfy-portail && python3 telegram_bot.py &
"""

import requests
import time
import logging

# ─── Configuration ────────────────────────────────────────────────
# >>> À MODIFIER <<<
TELEGRAM_TOKEN  = "123456:ABC-DEF1234ghIkl-zyx57W2v1u123ew11"
ALLOWED_IDS     = {"123456789"}           # Chat IDs autorisés
ESPSOMFY_IP     = "192.168.1.X"           # IP de l'ESP32
SHADE_ID        = 1                       # ID du portail dans ESPSomfy-RTS
# ──────────────────────────────────────────────────────────────────

logging.basicConfig(level=logging.INFO, format="%(asctime)s %(message)s")
log = logging.getLogger(__name__)

TG_BASE  = f"https://api.telegram.org/bot{TELEGRAM_TOKEN}"
ESP_BASE = f"http://{ESPSOMFY_IP}:8081"

HELP = (
    "🏠 *Portail Somfy*\n\n"
    "/ouvrir — Ouvrir le portail\n"
    "/fermer — Fermer le portail\n"
    "/stop   — Stop / position intermédiaire\n"
    "/statut — Statut du système"
)

# ─── Fonctions utilitaires ────────────────────────────────────────

def envoyer_telegram(chat_id, texte):
    """Envoie un message Telegram."""
    url = f"{TG_BASE}/sendMessage"
    try:
        requests.post(url, json={"chat_id": chat_id, "text": texte, "parse_mode": "Markdown"}, timeout=5)
    except Exception as e:
        log.error(f"Erreur Telegram : {e}")

def commander(cmd):
    """Envoie une commande à ESPSomfy-RTS."""
    url = f"{ESP_BASE}/shadeCommand?shadeId={SHADE_ID}&command={cmd}"
    try:
        r = requests.get(url, timeout=5)
        return r.status_code == 200
    except Exception as e:
        log.error(f"Erreur ESPSomfy : {e}")
        return False

def traiter_message(msg):
    """Traite un message entrant."""
    chat_id = msg.get("chat", {}).get("id")
    texte   = msg.get("text", "").strip().lower()

    if chat_id not in ALLOWED_IDS:
        log.warning(f"Chat {chat_id} non autorisé")
        return

    log.info(f"← {chat_id}: {texte}")

    if texte in ("/ouvrir", "ouvrir"):
        ok = commander("up")
        envoyer_telegram(chat_id, "✅ Portail ouvert" if ok else "❌ Erreur")
    elif texte in ("/fermer", "fermer"):
        ok = commander("down")
        envoyer_telegram(chat_id, "✅ Portail fermé" if ok else "❌ Erreur")
    elif texte in ("/stop", "stop"):
        ok = commander("my")
        envoyer_telegram(chat_id, "✅ Stop" if ok else "❌ Erreur")
    elif texte in ("/statut", "statut"):
        envoyer_telegram(chat_id, "🟢 Système actif")
    elif texte in ("/start", "aide", "/aide", "help", "/help"):
        envoyer_telegram(chat_id, HELP)
    else:
        envoyer_telegram(chat_id, "❓ Commande inconnue. Envoie /aide")

# ─── Boucle principale ────────────────────────────────────────────

def main():
    log.info("🤖 Bot Telegram Somfy démarré")
    dernier_offset = 0

    while True:
        try:
            url = f"{TG_BASE}/getUpdates?offset={dernier_offset}&timeout=30"
            r = requests.get(url, timeout=35)
            data = r.json()

            for update in data.get("result", []):
                dernier_offset = update["update_id"] + 1
                msg = update.get("message")
                if msg:
                    traiter_message(msg)

        except requests.Timeout:
            pass  # Normal, timeout long polling
        except Exception as e:
            log.error(f"Erreur : {e}")
            time.sleep(10)

if __name__ == "__main__":
    main()
