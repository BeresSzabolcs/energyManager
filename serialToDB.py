import serial
import json
import mysql.connector
import time
import os
from datetime import datetime
import sys
import re
from serial.tools import list_ports # Hozzáadva az automatikus portkereséshez
from copy import copy # copy importálása az esetleges jövőbeli mély másolási igényekhez
import subprocess
import platform

# --- KONSTANSOK ÉS ALAPBEÁLLÍTÁSOK ---

# A keresendő hardver azonosítók listája (VID, PID)
# Lefedjük vele az eredeti és a leggyakoribb Arduino Mega klónokat is.
KERESETT_AZONOSITOK = [
    (0x2341, 0x0042), # Eredeti Arduino Mega
    (0x1A86, 0x7523), # CH340/CH341 (Kínai klón)
    (0x0403, 0x6001)  # FTDI (Régebbi eredeti vagy klón)
]

# Adatbázis kapcsolati adatok
DB_CONFIG = {
    "host": "localhost",
    "user": "energymanager",
    "password": "821012",
    "database": "energy-manager"
}

# Változók listája, amiket lekérdezünk az adatbázisból és küldünk az Arduinonak
VARS_TO_COMMAND = [
    "current_temp", "target_temp", "heating_is", "collector_is", "water_circulation_is",
    "gas_boiler", "heater_pump", "collector_pump", "water_pump", "AC_incoming",
    "AC_heating", "AC_remote", "AC_heating_element", "bypass_valve", "collector_valve",
    "outer_temp", "heater_pressure", "heater_outgoing_temp", "heater_incoming_temp",
    "heater_incoming_temp1", "heater_incoming_temp2", "heater_incoming_temp3",
    "heater_tank_temp", "heater_wood_burning_temp", "hot_water_tank_temp",
    "collector_pressure_air", "collector_pressure_water", "collector_outgoing_temp",
    "collector_incoming_temp", "collector_head_temp", "collector_tank_level",
    "collector_starting_faults", "hot_water_outgoing_temp", "water_pressure",
    "max_hot_water_temp", "min_hot_water_temp", "hot_water_incoming_temp",
    "heating_mode", "max_outgoing_temp", "target_outgoing_temp", "system_error", "dT"
]

# Hibakódok és hozzájuk tartozó üzenetek szótára
ERROR_MESSAGES = {
    0: "Nincs",
    1: "Teljes leállás. Több egyidejű hiba történt.",
    2: "Fűtés kimenő hőmérő hiba",
    3: "Fűtéstartály hőmérő hiba",
    4: "Nappali szobahőmérő hiba",
    5: "Fűtés nyomás hiba",
    6: "Fűtéstartály túlhevült",
    7: "Kollektor bejövő hőmérő hiba",
    8: "Kollektor víznyomás hiba",
    9: "Drain-Back tartály vízszintje alacsony",
    10: "Fűtéstartály hőmérő hiba",
    11: "Melegvíz tartály (HMV) hőmérő hiba",
    12: "Melegvíztartály túlhevült",
    13: "CAN-BUS kommunikációs hiba",
    14: "Melegvíz tartály hőmérő hiba",
    15: "Rendszer túlmelegedés",
    16: "Fagyveszély"
}

# ANSI színkódok
RESET = "\033[0m"
BOLD = "\033[1m"
BLACK = "\033[30m"
RED = "\033[31m"
GREEN = "\033[32m"
YELLOW = "\033[33m"
BLUE = "\033[34m"
MAGENTA = "\033[35m"
CYAN = "\033[36m"
WHITE = "\033[37m"
BG_BLACK = "\033[40m"
BG_RED = "\033[41m"
BG_GREEN = "\033[42m"
BG_YELLOW = "\033[43m"
BG_BLUE = "\033[44m"
BG_MAGENTA = "\033[45m"
BG_CYAN = "\033[46m"
BG_WHITE = "\033[47m"

# Időbeállítások másodpercben
MAX_DELAY_SECONDS = 15
RECORD_INTERVAL_SECONDS = 600
RETRY_DELAY_SECONDS = 5 # Az új, 5 másodperces várakozás

# Globális változók inicializálása
ser = None
mydb = None
last_update_time = int(time.time())
last_record_time = int(time.time())
last_known_status = {}
IDŐZÍTÉS_INAKTIV_PERC = 15
TARGET_DISPLAY = ":0"
keep_screen_is = 0

# --- FÜGGVÉNYEK ---

# A korábbi __run_xset függvényt ez váltja fel:
def _run_os_command(command_list: list, os_name: str, target_time: str = None):
    """
    Futtatja a megadott parancsot Linux (xset) vagy Windows (powercfg) alatt.
    Garantálja, hogy nem dob kivételt, így a szkript nem áll le.
    """
    
    # LINUX (xset) ESET
    if os_name == "Linux":
        # A környezeti változókat csak Linux alatt adjuk át
        env_vars = dict(os.environ, DISPLAY=TARGET_DISPLAY, XAUTHORITY="/home/energymanager/.Xauthority")
        try:
            # check=False: NEM dob kivételt, ha a parancs hibakóddal tér vissza.
            subprocess.run(
                command_list,
                check=False, 
                env=env_vars,
                stdout=subprocess.PIPE,
                stderr=subprocess.PIPE
            )
            # print(f"Linux parancs OK: {' '.join(command_list)}") # Hibakereséshez
        except Exception as e:
            # Bármilyen alacsony szintű hiba (pl. subprocess indítási hiba) esetén is folytatja.
            # print(f"Linux képernyő-vezérlési hiba: {e}") # Hibakereséshez
            pass 

    # WINDOWS (powercfg) ESET
    elif os_name == "Windows":
        try:
            # A powercfg parancs a time-ot másodpercben várja.
            # Hálózati (AC) és Akkumulátoros (DC) módot külön állítunk.
            # A shell=True itt szükséges a parancs feldolgozásához
            
            # AC (Hálózati) mód
            subprocess.run(
                ["powercfg", "-x", "-monitor-timeout-ac", target_time],
                check=False, # NEM dob kivételt!
                shell=True,
                stdout=subprocess.PIPE,
                stderr=subprocess.PIPE
            )
            # DC (Akkumulátoros) mód
            subprocess.run(
                ["powercfg", "-x", "-monitor-timeout-dc", target_time],
                check=False, # NEM dob kivételt!
                shell=True,
                stdout=subprocess.PIPE,
                stderr=subprocess.PIPE
            )
            # print(f"Windows parancs OK: monitor timeout {target_time}s") # Hibakereséshez
        except Exception as e:
            # Bármilyen alacsony szintű hiba esetén folytatja.
            # print(f"Windows képernyő-vezérlési hiba: {e}") # Hibakereséshez
            pass

def screen_on():
    global keep_screen_is
    """ Beállítja a monitort "soha ne aludjon el" módra (0 másodperc). """
    
    if keep_screen_is == 0:
        current_os = platform.system()
        
        if current_os == "Linux":
            # 1. Képernyővédő és Elsötétítés tiltása
            _run_os_command(["xset", "s", "0", "0"], "Linux")
            
            # 2. DPMS tiltása
            _run_os_command(["xset", "-dpms"], "Linux")
            
        elif current_os == "Windows":
            # WINDOWS: powercfg monitor timeout 0 (soha)
            # A segédfüggvény két parancsot is futtat (AC és DC) 
            # A parancs fut, a hibák nem állítják meg a szkriptet.
            _run_os_command(None, "Windows", "0") 
            
        # Ha a beállítási kísérlet megtörtént, frissítjük az állapotot, 
        # függetlenül a beállítás sikerességétől (bár ez a globális állapot)
        keep_screen_is = 1

def delayed_screen():
    global keep_screen_is
    """ Visszaállítja a monitort az inaktív időzítésre (pl. 15 perc). """
    
    if keep_screen_is == 1:
        seconds = str(IDŐZÍTÉS_INAKTIV_PERC * 60)
        current_os = platform.system()

        if current_os == "Linux":
            # 1. Képernyővédő és Elsötétítés időzítése
            _run_os_command(["xset", "s", seconds, seconds], "Linux")
            
            # 2. DPMS időzítése
            # DPMS engedélyezése
            _run_os_command(["xset", "+dpms"], "Linux")
            # DPMS időzítés beállítása
            _run_os_command(["xset", "dpms", seconds, seconds, seconds], "Linux")
            
        elif current_os == "Windows":
            # WINDOWS: powercfg monitor timeout <seconds>
            # A parancs fut, a hibák nem állítják meg a szkriptet.
            _run_os_command(None, "Windows", seconds)

        # Ha a visszaállítási kísérlet megtörtént, frissítjük az állapotot
        keep_screen_is = 0


def find_arduino_mega_port(azonosito_lista):
    """
    Megkeresi a csatlakoztatott Arduino Mega eszközt (vagy klónt) a VID/PID alapján.
    Visszatér a port nevével ('COMX' vagy '/dev/tty...'), vagy None-nal.
    """
    ports = list_ports.comports()
    for port in ports:
        for vid, pid in azonosito_lista:
            if port.vid == vid and port.pid == pid:
                return port.device 
                
    return None

def get_formatted_float(value, default_value='N/A', format_specifier='<6.2f'):
    """
    Biztonságosan float-tá alakítja, és formázza az értéket.
    Ha nem lehetséges, a default_value-val tér vissza.
    """
    try:
        if isinstance(value, (int, float)):
            return format(value, format_specifier)
        return format(float(value), format_specifier)
    except (ValueError, TypeError):
        return default_value

def get_db_connection():
    try:
        conn = mysql.connector.connect(**DB_CONFIG)
        print("Adatbázis kapcsolat sikeres.")
        return conn
    except mysql.connector.Error as err:
        print(f"Adatbázis kapcsolódási hiba: {err}")
        return None

def get_serial_connection(port):
    # Eredeti 'get_serial_connection' módosítva a port paraméter fogadására
    print(f"Port nyitása folyamatban a(z) {port} porton...")
    try:
        s = serial.Serial(
            port=port,
            baudrate=115200,
            parity=serial.PARITY_NONE,
            stopbits=serial.STOPBITS_ONE,
            bytesize=serial.EIGHTBITS,
            timeout=5
        )
        print("Port nyitva. Várakozás a fűtésvezérlő inicializálására...")
        time.sleep(5)
        global last_update_time
        last_update_time = int(time.time())
        s.flushInput()
        print(f"Eszköz készen áll. Adatokra várunk a(z) {port} porton.\n")
        return s
    except serial.SerialException as e:
        # A várakozási logikát áttettük a main_loop-ba, itt csak kiírjuk a hibát
        print(f"Soros port hiba a(z) {port} porton: {e}. Ellenőrizd a portot vagy az eszköz csatlakozását.")
        return None
    except Exception as e:
        print(f"Ismeretlen hiba a soros port nyitása során: {e}")
        return None

def fetch_commands_from_db(cursor):
    commands = {}
    try:
        placeholders = ', '.join([f'`{var}`' for var in VARS_TO_COMMAND])
        sql = f"SELECT {placeholders} FROM commands WHERE `id` = 1"
        cursor.execute(sql)
        result = cursor.fetchone()
        if result:
            for i, var in enumerate(VARS_TO_COMMAND):
                if result[i] != -1:
                    commands[var] = result[i]
        return commands
    except mysql.connector.Error as err:
        print(f"Adatbázis lekérdezési hiba (parancsok): {err}")
        return {}
    except Exception as e:
        print(f"Ismeretlen hiba parancsok lekérdezésekor: {e}")
        return {}

def clear_commands_in_db(cursor, db_conn):
    try:
        set_clauses = [f"`{var}` = '-1'" for var in VARS_TO_COMMAND]
        sql = f"UPDATE commands SET {', '.join(set_clauses)} WHERE 1"
        cursor.execute(sql)
        db_conn.commit()
    except mysql.connector.Error as err:
        print(f"Hiba a parancsok törlésekor az adatbázisban: {err}")
    except Exception as e:
        print(f"Ismeretlen hiba parancsok törlésekor: {e}")

def update_current_status_in_db(cursor, db_conn, status_data):
    try:
        columns = status_data.keys()
        values = [status_data[key] for key in columns]
        
        set_clauses = [f"`{col}` = %s" for col in columns]
        sql = f"UPDATE current SET {', '.join(set_clauses)}, `datetime` = NOW() WHERE 1"
        
        cursor.execute(sql, tuple(values))
        db_conn.commit()
    except mysql.connector.Error as err:
        print(f"Hiba az aktuális adatok frissítésekor az adatbázisban: {err}")
    except Exception as e:
        print(f"Ismeretlen hiba az aktuális adatok frissítésekor: {e}")
        
def log_status_to_db(cursor, db_conn, status_data):
    try:
        columns = ', '.join([f'`{key}`' for key in status_data.keys()])
        values_placeholders = ', '.join(['%s'] * len(status_data))
        sql = f"INSERT INTO status (id, datetime, {columns}) VALUES (0, NOW(), {values_placeholders})"
        
        cursor.execute(sql, tuple(status_data.values()))
        db_conn.commit()
        print("Státusz adatok beillesztése az adatbázisba sikeres.")
    except mysql.connector.Error as err:
        print(f"Hiba a státusz adatok beillesztésekor az adatbázisba: {err}")
    except Exception as e:
        print(f"Ismeretlen hiba státusz adatok beillesztésekor: {e}")

def log_raw_data_to_file_and_db(cursor, db_conn, raw_data):
    now = datetime.now()
    # date = now.strftime("%Y-%m-%d") # commented out unused variable
    # date_and_time = now.strftime("%Y-%m-%d %H:%M:%S") # commented out unused variable
    
    # Eredeti fájl logolás kommentben maradt, ahogy az eredeti kódban volt
    
    try:
        sql = "INSERT INTO logs (id, datetime, log) VALUES (0, NOW(), %s)"
        cursor.execute(sql, (raw_data,))
        db_conn.commit()
    except mysql.connector.Error as err:
        print(f"Hiba a log adatok beillesztésekor az adatbázisba: {err}")
    except Exception as e:
        print(f"Ismeretlen hiba log adatok beillesztésekor: {e}")

def align_text(text_with_ansi, width, align='<'):
    ansi_escape = re.compile(r'\x1B\[[0-?]*[ -/]*[@-~]')
    clean_text = ansi_escape.sub('', text_with_ansi)
    
    text_len = len(clean_text)
    padding_needed = width - text_len
    
    if padding_needed <= 0:
        return text_with_ansi
    
    if align == '<':
        return f"{text_with_ansi}{' ' * padding_needed}"
    elif align == '>':
        return f"{' ' * padding_needed}{text_with_ansi}"
    elif align == '^':
        left_padding = padding_needed // 2
        right_padding = padding_needed - left_padding
        return f"{' ' * left_padding}{text_with_ansi}{' ' * right_padding}"
    return text_with_ansi
    
def display_status(status):
    #os.system('cls' if os.name == 'nt' else 'clear')
    if os.name == 'nt':
        os.system('cls')
    else:
        # A \033[2J ANSI escape sequence az egész képernyőt törli,
        # a \033[H pedig a kurzort a bal felső sarokba mozgatja.
        # Ez még akkor is működik, ha a 'clear' parancs hibaüzenetet ad.
        sys.stdout.write('\033[H\033[2J')
        sys.stdout.flush()
        
    current_time = datetime.now().strftime("%H:%M:%S")
    error_message = ERROR_MESSAGES.get(status.get('system_error', 0), "Ismeretlen hiba")
    
    heater_pump = int(status.get("heater_pump", 0))
    system_error = int(status.get("system_error", 0))
    
    if heater_pump == 1 or system_error != 0:
        screen_on()
    else:
        delayed_screen()

    # ---
    ## Fűtés
    #---
    print(f"\n {BOLD}Fűtés {RESET} ")
    print("-----------------------------------------------------------------------------------")
    LABEL_WIDTH = 28
    VALUE_WIDTH = 18

    print(f"  {align_text(f'{CYAN}Aktuális hőmérséklet:{RESET}', LABEL_WIDTH)}{get_formatted_float(status.get('current_temp', 0.0)) } °C  |  "
          f"{align_text(f'{CYAN}Beállított hőmérséklet:{RESET}', LABEL_WIDTH)}{get_formatted_float(status.get('target_temp', 0.0)) } °C")

    print(f"  {align_text(f'{CYAN}Fűtés bekapcsolva:{RESET}', LABEL_WIDTH)}{status.get('heating_is', 'N/A'):<9}  |  "
          f"{align_text(f'{CYAN}Szivattyú bekapcsolva:{RESET}', LABEL_WIDTH)}{status.get('heater_pump', 'N/A'):<9}")

    print(f"  {align_text(f'{BOLD}{YELLOW}Tartály hőmérséklet:{RESET}', LABEL_WIDTH)}{BOLD}{YELLOW}{get_formatted_float(status.get('heater_tank_temp', 0.0))} °C {RESET} |  "
          f"{align_text(f'{CYAN}Cél kimenő hőmérséklet:{RESET}', LABEL_WIDTH)}{get_formatted_float(status.get('target_outgoing_temp', 0.0))} °C")

    print(f"  {align_text(f'{CYAN}Valós kimenő hőmérséklet:{RESET}', LABEL_WIDTH)}{get_formatted_float(status.get('heater_outgoing_temp', 0.0))} °C  |  "
          f"{align_text(f'{CYAN}Bypass szelepállás:{RESET}', LABEL_WIDTH)}{status.get('bypass_valve', 'N/A'):<7}%")

    print(f"  {align_text(f'{CYAN}Visszatérő hőmérséklet:{RESET}', LABEL_WIDTH)}{get_formatted_float(status.get('heater_incoming_temp', 0.0))} °C  |  "
          f"{align_text(f'{CYAN}Visszatérő strang 1:{RESET}', LABEL_WIDTH)}{get_formatted_float(status.get('heater_incoming_temp1', 0.0))} °C")

    print(f"  {align_text(f'{CYAN}Visszatérő strang 2:{RESET}', LABEL_WIDTH)}{get_formatted_float(status.get('heater_incoming_temp2', 0.0))} °C  |  "
          f"{align_text(f'{CYAN}Visszatérő strang 3:{RESET}', LABEL_WIDTH)}{get_formatted_float(status.get('heater_incoming_temp3', 0.0))} °C")

    print(f"  {align_text(f'{BOLD}{YELLOW}Fatüzelésű kazán:{RESET}', LABEL_WIDTH)}{BOLD}{YELLOW}{get_formatted_float(status.get('heater_wood_burning_temp', 0.0))} °C {RESET} |  "
          f"{align_text(f'{CYAN}Nyomás:{RESET}', LABEL_WIDTH)}{get_formatted_float(status.get('heater_pressure', 0.0))} bar")

    print(f"  {align_text(f'{CYAN}Elektromos fűtés engedély:{RESET}', LABEL_WIDTH)}{status.get('AC_heating', 'N/A'):<9}  |  "
          f"{align_text(f'{CYAN}Elektromos bemenet állapot:{RESET}', LABEL_WIDTH)}{status.get('AC_incoming', 'N/A'):<9}")

    print(f"  {align_text(f'{CYAN}Elektromos tartályfűtés:{RESET}', LABEL_WIDTH)}{status.get('AC_remote', 'N/A'):<9}  |  "
          f"{align_text(f'{CYAN}Delta T:{RESET}', LABEL_WIDTH)}{get_formatted_float(status.get('dT', 0.0))} °C")

    print(f"  {align_text(f'{CYAN}Max kimenő hőmérséklet:{RESET}', LABEL_WIDTH)}{get_formatted_float(status.get('max_outgoing_temp', 0.0))} °C  |  "
          f"{align_text(f'{CYAN}Fűtőbetét mérete:{RESET}', LABEL_WIDTH)}{status.get('AC_heating_element', 'N/A'):<6} W")

    # ---
    ## Kollektor
    #---
    print(f"\n {BOLD}Kollektor {RESET} ")
    print("-----------------------------------------------------------------------------------")
    print(f"  {align_text(f'{CYAN}Kollektor bekapcsolva:{RESET}', LABEL_WIDTH)}{status.get('collector_is', 'N/A'):<9}  |  "
          f"{align_text(f'{CYAN}Fűtés tartály hőmérséklet:{RESET}', LABEL_WIDTH)}{get_formatted_float(status.get('heater_tank_temp', 0.0))} °C")

    print(f"  {align_text(f'{CYAN}HMV tartály hőmérséklet:{RESET}', LABEL_WIDTH)}{get_formatted_float(status.get('hot_water_tank_temp', 0.0))} °C  |  "
          f"{align_text(f'{CYAN}Fej hőmérséklet:{RESET}', LABEL_WIDTH)}{get_formatted_float(status.get('collector_head_temp', 0.0))} °C")

    print(f"  {align_text(f'{CYAN}Bejövő cső hőmérséklet:{RESET}', LABEL_WIDTH)}{get_formatted_float(status.get('collector_incoming_temp', 0.0))} °C  |  "
          f"{align_text(f'{CYAN}Kimenő cső hőmérséklet:{RESET}', LABEL_WIDTH)}{get_formatted_float(status.get('collector_outgoing_temp', 0.0))} °C")

    print(f"  {align_text(f'{CYAN}Drain-Back tartály szint:{RESET}', LABEL_WIDTH)}{status.get('collector_tank_level', 'N/A'):<9}  |  "
          f"{align_text(f'{CYAN}Kollektor szivattyú:{RESET}', LABEL_WIDTH)}{status.get('collector_pump', 'N/A'):<9}")

    print(f"  {align_text(f'{CYAN}Kollektor szelep:{RESET}', LABEL_WIDTH)}{status.get('collector_valve', 'N/A'):<7} %  |  "
          f"{align_text(f'{CYAN}Kollektor víz nyomás:{RESET}', LABEL_WIDTH)}{get_formatted_float(status.get('collector_pressure_water', 0.0))} bar")

    # ---
    ## HMV (Használati Melegvíz)
    #---
    print(f"\n {BOLD}HMV {RESET} ")
    print("-----------------------------------------------------------------------------------")
    print(f"  {align_text(f'{CYAN}HMV keringetés:{RESET}', LABEL_WIDTH)}{status.get('water_circulation_is', 'N/A'):<9}  |  "
          f"{align_text(f'{CYAN}HMV kimenő hőmérséklet:{RESET}', LABEL_WIDTH)}{get_formatted_float(status.get('hot_water_outgoing_temp', 0.0))} °C")

    print(f"  {align_text(f'{CYAN}HMV visszatérő hőmérséklet:{RESET}', LABEL_WIDTH)}{get_formatted_float(status.get('hot_water_incoming_temp', 0.0))} °C  |  "
          f"{align_text(f'{CYAN}Bekapcsolási küszöb:{RESET}', LABEL_WIDTH)}{get_formatted_float(status.get('min_hot_water_temp', 0.0))} °C")

    print(f"  {align_text(f'{BOLD}{YELLOW}HMV tartály hőmérséklet:{RESET}', LABEL_WIDTH)}{BOLD}{YELLOW}{get_formatted_float(status.get('hot_water_tank_temp', 0.0))} °C {RESET} |  "
          f"{align_text(f'{CYAN}HMV szivattyú:{RESET}', LABEL_WIDTH)}{status.get('water_pump', 'N/A'):<11}")

    print(f"  {align_text(f'{CYAN}HMV nyomás:{RESET}', LABEL_WIDTH)}{get_formatted_float(status.get('water_pressure', 0.0))} bar")

    # ---
    ## Hibatároló
    #---
    print(f"\n {BOLD}Hibatároló {RESET} ")
    print("-----------------------------------------------------------------------------------")
    print(f"  {align_text(f'{YELLOW}Hibakód:{RESET}', LABEL_WIDTH)}{status.get('system_error', 'N/A'):<9}  |  "
          f"{align_text(f'{YELLOW}Hibaüzenet:{RESET}', LABEL_WIDTH)}{error_message}")

    print(f"\n Utolsó frissítés időpontja: {current_time}\n")


def run_data_processing_session(ser_conn, db_conn):
    global last_update_time, last_record_time, last_known_status

    while True:
        current_unix_time = int(time.time())
        if last_update_time + MAX_DELAY_SECONDS < current_unix_time:
            print("\nAdatfolyam időtúllépés. Újrapróbálkozás...\n")
            # A SerialException dobása megszakítja a munkamenetet, 
            # ami visszadob a fő ciklusba, ahol újrapróbálkozunk.
            raise serial.SerialException("Adatfolyam időtúllépés, újrapróbálkozás.")

        try:
            mycursor = db_conn.cursor()

            # Parancsok küldése az Arduinónak az adatbázisból (változatlan)
            commands_to_send = fetch_commands_from_db(mycursor)
            if commands_to_send:
                command_json = json.dumps(commands_to_send)
                print(f"Küldendő parancs: {command_json}")
                ser_conn.write(command_json.encode('utf-8'))
                ser_conn.flush()
                clear_commands_in_db(mycursor, db_conn)

            # Adatok olvasása az Arduinótól
            if ser_conn.in_waiting > 0:
                data = ""
                while ser_conn.in_waiting > 0:
                    line = ser_conn.readline().rstrip().decode('UTF-8')
                    if line.startswith('{') and line.endswith('}'):
                        data = line
                        break
                    else:
                        if line:
                            print(f"{line}")
                            log_raw_data_to_file_and_db(mycursor, db_conn, line)

                if data:
                    try:
                        status_update = json.loads(data)
                        last_update_time = int(time.time())

                        # Itt van az új logika
                        # Ellenőrizzük, hogy a beérkezett adatsor tartalmaz-e olyan kulcsot, ami nem megengedett
                        if any(key not in VARS_TO_COMMAND for key in status_update.keys()):
                            # Ha találunk egy érvénytelen kulcsot, eldobjuk az egész adatsort
                            invalid_keys = [key for key in status_update.keys() if key not in VARS_TO_COMMAND]
                            print(f"Érvénytelen kulcsok a beérkezett adatokban: {invalid_keys}. Adat eldobva.")
                            log_raw_data_to_file_and_db(mycursor, db_conn, f"Érvénytelen kulcsok: {invalid_keys} | Adat: {data}")
                            continue # Ugrás a ciklus következő iterációjára

                        # Frissítjük a globális állapotot a beérkezett, valid adatokkal
                        last_known_status.update(status_update)

                        # A teljes adatsor frissítése
                        update_current_status_in_db(mycursor, db_conn, last_known_status)

                        # Ellenőrizzük, hogy a beérkezett adatsor teljes-e ÉS a 10 perces intervallum is letelt-e
                        if len(status_update) == len(VARS_TO_COMMAND) and current_unix_time > last_record_time + RECORD_INTERVAL_SECONDS:
                            # Ha az adatsor teljes, akkor beírjuk a status táblába is
                            print(f"Teljes adatsor beérkezett, status tábla frissítése...")
                            log_status_to_db(mycursor, db_conn, last_known_status)
                            last_record_time = current_unix_time # Frissítjük az utolsó rekord időpontját

                        display_status(last_known_status)
                        
                    except json.JSONDecodeError as e:
                        # Ez a blokk fut le, ha a JSON formátum sérült, ekkor eldobja az adatot.
                        print(f"Érvénytelen JSON formátum a fűtésvezérlőtől: '{data}'. Hiba: {e}. Adat eldobva.")
                        log_raw_data_to_file_and_db(mycursor, db_conn, f"JSON hiba: {e} | Adat: {data}")

                    except Exception as e:
                        print(f"Hiba az adatok feldolgozása/kiírása/mentése során: {e}")
                        log_raw_data_to_file_and_db(mycursor, db_conn, f"Feldolgozási hiba: {e} | Adat: {data}")

            mycursor.close()
            time.sleep(0.1)

        except serial.SerialException:
            raise
        except mysql.connector.Error:
            raise
        except Exception as e:
            print(f"Nem várt hiba történt az adatfeldolgozási munkamenetben: {e}. Folytatás...")
            time.sleep(1)


def main_loop():
    global ser, mydb

    try:
        while True:
            try:
                # 1. Adatbázis kapcsolódás kezelése
                if mydb is None or not mydb.is_connected():
                    mydb = get_db_connection()
                    if mydb is None:
                        print(f"Adatbázis kapcsolódás sikertelen, újrapróbálkozás {RETRY_DELAY_SECONDS} másodperc múlva...")
                        time.sleep(RETRY_DELAY_SECONDS)
                        continue

                # 2. Soros port keresése és csatlakozás kezelése
                if ser is None or not ser.is_open:
                    port_name = find_arduino_mega_port(KERESETT_AZONOSITOK)

                    if port_name is None:
                        print(f"Soros port kapcsolódás sikertelen: Arduino Mega eszköz nem található. Újrapróbálkozás {RETRY_DELAY_SECONDS} másodperc múlva...")
                        time.sleep(RETRY_DELAY_SECONDS)
                        continue
                    
                    # Ha a portot megtaláltuk, megpróbálunk csatlakozni hozzá
                    ser = get_serial_connection(port_name) 
                    
                    if ser is None:
                        # Ha a csatlakozás sikertelen (pl. engedélyezési hiba), 
                        # a get_serial_connection már kiírta a hibát, itt csak várunk és újrakezdjük.
                        print(f"Kapcsolódás a(z) {port_name} porthoz sikertelen, újrapróbálkozás {RETRY_DELAY_SECONDS} másodperc múlva...")
                        time.sleep(RETRY_DELAY_SECONDS)
                        continue
                        
                
                # 3. Adatfeldolgozási munkamenet indítása
                print("Kapcsolatok létrejöttek. Adatfeldolgozási munkamenet indítása...")
                run_data_processing_session(ser, mydb)

            except serial.SerialException as e:
                # Soros port hiba (pl. időtúllépés, vagy kihúzták az eszközt)
                print(f"\nSoros port hiba a fő ciklusban: {e}. Kapcsolat megszakadt, újrapróbálkozás...\n")
                if mydb and mydb.is_connected():
                    try:
                        mycursor = mydb.cursor()
                        # Logoljuk a hibát az adatbázisba
                        log_raw_data_to_file_and_db(mycursor, mydb, f"Soros port hiba a fő ciklusban: {e}")
                        mycursor.close()
                    except Exception as log_e:
                        print(f"Hiba a logolás során a soros port hibánál: {log_e}")
                if ser:
                    try:
                        ser.close()
                    except Exception as close_e:
                        print(f"Hiba a soros port zárásakor: {close_e}")
                ser = None
                time.sleep(RETRY_DELAY_SECONDS) # Várakozás újrapróbálkozás előtt
            except mysql.connector.Error as e:
                # Adatbázis hiba
                print(f"\nAdatbázis hiba a fő ciklusban: {e}. Kapcsolat megszakadt, újrapróbálkozás...\n")
                if mydb:
                    try:
                        mydb.close()
                    except Exception as close_e:
                        print(f"Hiba az adatbázis kapcsolat zárásakor: {close_e}")
                mydb = None
                time.sleep(RETRY_DELAY_SECONDS) # Várakozás újrapróbálkozás előtt
            except Exception as e:
                print(f"\nNem várt hiba történt a fő ciklusban: {e}. Folytatás...\n")
                time.sleep(RETRY_DELAY_SECONDS)
            except KeyboardInterrupt:
                print("\nProgram leállítása felhasználói kérésre (Ctrl+C). Erőforrások felszabadítása...\n")
                break
    finally:
        print("--- Erőforrások lezárása... ---")
        if ser and ser.is_open:
            try:
                ser.close()
                print("Soros port sikeresen lezárva.")
            except Exception as e:
                print(f"Hiba a soros port zárásakor a leállás során: {e}")
                
        if mydb and mydb.is_connected():
            try:
                mydb.close()
                print("Adatbázis kapcsolat sikeresen lezárva.")
            except Exception as e:
                print(f"Hiba az adatbázis kapcsolat zárásakor a leállás során: {e}")
                
        print("Program leállt.")


# --- PROGRAM INDÍTÁSA ---
if __name__ == "__main__":
    main_loop()
