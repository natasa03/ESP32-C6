ESP32-C6 SoftAP – Otkrivanje i registracija klijenata (IP, MAC, Hostname)

Opis projekta
Ovaj firmware pretvara ESP32-C6 u Wi-Fi SoftAP sa malim HTTP portalom za registraciju. 
Čim se klijent (telefon/laptop/RPi) poveže na ESP-ov AP, sistem automatski bilježi MAC i dodijeljeni IP (iz događaja mrežnog steka), a korisnik kroz web formu dostavlja Hostname. Sve tri informacije se uparuju i prikazuju u serijskom monitoru, što omogućava pouzdanu evidenciju klijenata i jednostavno testiranje komunikacije u lokalnoj mreži bez interneta.



ESP32-C6 SoftAP – Otkrivanje i registracija klijenata (IP, MAC, Hostname)

Verzije alata
- ESP-IDF: v6.0-dev
- Python: 3.10.15 (virtuelno okruženje ESP-IDF)
- CMake: 3.27
- esptool.py: 4.10.0

Pokretanje
U svakoj novoj terminal sesiji:
. ./export.sh
idf.py set-target esp32c
idf.py build
idf.py flash
idf.py monitor


Kako sistem dobija IP, MAC i Hostname
- MAC: iz Wi-Fi događaja WIFI_EVENT_AP_STACONNECTED.
- IP: iz IP događaja DHCP-a (IP_EVENT_ASSIGNED_IP_TO_CLIENT ili IP_EVENT_AP_STAIPASSIGNED).
- Hostname: klijent otvori http://192.168.4.1/ i pošalje POST /register sa poljem hostname. Baza uparuje hostname sa IP/MAC.
