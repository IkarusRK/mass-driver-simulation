#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
SISTEMA DE CONTROLE DE DISPARO ELETROMAGNÉTICO ORBITAL (ORBITAL MASS DRIVER)
Base Espacial de Alcântara (AEMDA) - Canhão Gaussiano / Coilgun de 8.5 km
"""

import sys
import os
import time
import math
import json
import random
from pathlib import Path

# Garantir UTF-8 no Windows mesmo em consoles cp1252
if hasattr(sys.stdout, "reconfigure"):
    try:
        sys.stdout.reconfigure(encoding="utf-8", errors="replace")
        sys.stderr.reconfigure(encoding="utf-8", errors="replace")
    except Exception:
        pass

# Suporte a cores no Windows
try:
    import colorama
    colorama.init(autoreset=False)
except ImportError:
    pass

# Suporte a áudio retro-sci-fi no Windows
SOUND_ENABLED = True
try:
    import winsound
    def play_beep(freq, duration_ms):
        if SOUND_ENABLED:
            try:
                winsound.Beep(int(freq), int(duration_ms))
            except Exception:
                pass
except ImportError:
    def play_beep(freq, duration_ms):
        pass

# Paleta de Cores ANSI 24-bit / 16-cores
RESET = "\033[0m"
BOLD = "\033[1m"
DIM = "\033[2m"

C_CYAN = "\033[96m"
C_BRIGHT_BLUE = "\033[94m"
C_GREEN = "\033[92m"
C_YELLOW = "\033[93m"
C_RED = "\033[91m"
C_MAGENTA = "\033[95m"
C_WHITE = "\033[97m"
C_ORANGE = "\033[38;5;208m"
C_DARK_GRAY = "\033[90m"
BG_BLUE = "\033[44m"
BG_DARK = "\033[40m"

PROJECT_ROOT = Path(__file__).parent


def clear_screen():
    os.system("cls" if os.name == "nt" else "clear")


def safe_input(prompt=""):
    if not sys.stdin.isatty() or "--non-interactive" in sys.argv:
        print(prompt)
        return ""
    try:
        return input(prompt)
    except (EOFError, KeyboardInterrupt):
        return ""


def load_project_configs():
    """Carrega dados reais dos arquivos de configuração do projeto."""
    configs = {
        "site": {},
        "payload": {},
        "array": {},
        "profile": {}
    }
    
    try:
        with open(PROJECT_ROOT / "config" / "launch_site.json", "r", encoding="utf-8") as f:
            configs["site"] = json.load(f)
    except Exception:
        configs["site"] = {
            "site_name": "Alcantara Equatorial Mass Driver Array (AEMDA)",
            "launcher_geometry": {"rail_length_m": 8500.0, "rail_elevation_angle_deg": 28.5}
        }
        
    try:
        with open(PROJECT_ROOT / "config" / "payload_specs.json", "r", encoding="utf-8") as f:
            configs["payload"] = json.load(f)
    except Exception:
        configs["payload"] = {
            "payload_id": "MDS-CUBE-800X",
            "class": "Medium Cargo Pod",
            "mass_specs": {"total_mass_kg": 900.0},
            "target_orbit": {"apogee_alt_km": 400.0, "perigee_alt_km": 380.0}
        }

    try:
        with open(PROJECT_ROOT / "config" / "magnetic_array.json", "r", encoding="utf-8") as f:
            configs["array"] = json.load(f)
    except Exception:
        configs["array"] = {"total_segments": 12, "magnetic_array": []}

    return configs


def print_banner():
    clear_screen()
    banner = f"""
{C_CYAN}╔════════════════════════════════════════════════════════════════════════════════════════════════════════════╗
║  {C_BRIGHT_BLUE}███████╗██╗     ███████╗████████╗██████╗  ██████╗ ███╗   ███╗ █████╗  ██████╗ ███╗   ██╗███████╗████████╗{C_CYAN}   ║
║  {C_BRIGHT_BLUE}██╔════╝██║     ██╔════╝╚══██╔══╝██╔══██╗██╔═══██╗████╗ ████║██╔══██╗██╔════╝ ████╗  ██║██╔════╝╚══██╔══╝{C_CYAN}   ║
║  {C_BRIGHT_BLUE}█████╗  ██║     █████╗     ██║   ██████╔╝██║   ██║██╔████╔██║███████║██║  ███╗██╔██╗ ██║█████╗     ██║{C_CYAN}      ║
║  {C_BRIGHT_BLUE}██╔══╝  ██║     ██╔══╝     ██║   ██╔══██╗██║   ██║██║╚██╔╝██║██╔══██║██║   ██║██║╚██╗██║██╔══╝     ██║{C_CYAN}      ║
║  {C_BRIGHT_BLUE}███████╗███████╗███████╗   ██║   ██║  ██║╚██████╔╝██║ ╚═╝ ██║██║  ██║╚██████╔╝██║ ╚████║███████╗   ██║{C_CYAN}      ║
║  {C_BRIGHT_BLUE}╚══════╝╚══════╝╚══════╝   ╚═╝   ╚═╝  ╚═╝ ╚═════╝ ╚═╝     ╚═╝╚═╝  ╚═╝ ╚═════╝ ╚═╝  ╚═══╝╚══════╝   ╚═╝{C_CYAN}      ║
║                                                                                                            ║
║  {C_WHITE}{BOLD}SISTEMA DE CONTROLE DE DISPARO ELETROMAGNÉTICO ORBITAL // MASS DRIVER 8.5 KM{RESET}{C_CYAN}                            ║
║  {C_YELLOW}ESTAÇÃO DE LANÇAMENTO: ALCÂNTARA EQUATORIAL ARRAY (AEMDA) // COILGUN STAGE-1{C_CYAN}                             ║
╚════════════════════════════════════════════════════════════════════════════════════════════════════════════╝{RESET}
"""
    print(banner)


def draw_hud(configs):
    print_banner()
    
    site = configs["site"]
    payload = configs["payload"]
    geom = site.get("launcher_geometry", {})
    mass = payload.get("mass_specs", {})
    orbit = payload.get("target_orbit", {})
    
    sound_status = f"{C_GREEN}[ATIVADO]{RESET}" if SOUND_ENABLED else f"{C_RED}[MUTADO]{RESET}"
    
    hud_content = f"""
{C_CYAN}┌─[ ESTADO DA PLATAFORMA ]────────────────────────────┐ ┌─[ STATUS DOS SISTEMAS DE CAMPO ]───────────────┐{RESET}
{C_CYAN}│{RESET}  Localização   : {C_WHITE}Alcântara, BR (-2.34°, -44.40°){RESET}     {C_CYAN}│ │{RESET}  Supercondutores : {C_GREEN}4.2 K (Hélio Líquido) [ESTÁVEL]{RESET} {C_CYAN}│{RESET}
{C_CYAN}│{RESET}  Extensão Guia : {C_WHITE}{geom.get('rail_length_m', 8500):,.0f} m (8.5 km tubular){RESET}        {C_CYAN}│ │{RESET}  Bancos Marx     : {C_GREEN}148.6 GJ / 150.0 GJ (99.1%){RESET}     {C_CYAN}│{RESET}
{C_CYAN}│{RESET}  Ângulo Azimute: {C_WHITE}90.0° LESTE (Impulso Equatorial){RESET}    {C_CYAN}│ │{RESET}  Vácuo do Tubo   : {C_GREEN}1.12e-4 Torr [SELADO]{RESET}           {C_CYAN}│{RESET}
{C_CYAN}│{RESET}  Elevação Rampa: {C_WHITE}{geom.get('rail_elevation_angle_deg', 28.5):.1f}° (Trajetória Ótima){RESET}        {C_CYAN}│ │{RESET}  Segmentos Ativos: {C_CYAN}12 / 12 Bobinas Prontas{RESET}         {C_CYAN}│{RESET}
{C_CYAN}└─────────────────────────────────────────────────────┘ └────────────────────────────────────────────────┘{RESET}

{C_CYAN}┌─[ CARGA ÚTIL & VETOR ORBITAL ]──────────────────────┐ ┌─[ TELEMETRIA E CONTROLES ]──────────────────────┐{RESET}
{C_CYAN}│{RESET}  ID da Carga   : {C_YELLOW}{payload.get('payload_id', 'MDS-CUBE-800X')}{RESET} ({payload.get('class', 'Cargo')}) {C_CYAN}│ │{RESET}  Áudio de Disparo : {sound_status}                    {C_CYAN}│{RESET}
{C_CYAN}│{RESET}  Massa Total   : {C_WHITE}{mass.get('total_mass_kg', 900.0):.1f} kg{RESET} (Carga + Sabot)        {C_CYAN}│ │{RESET}  Alinhamento Mag  : {C_GREEN}0.018 mm (Tolerância OK){RESET}       {C_CYAN}│{RESET}
{C_CYAN}│{RESET}  Órbita Alvo   : {C_WHITE}LEO Circular {orbit.get('apogee_alt_km', 400):.0f} km x {orbit.get('perigee_alt_km', 380):.0f} km{RESET}    {C_CYAN}│ │{RESET}  Velocidade Alvo  : {C_CYAN}8,450 m/s (Mach 24.8){RESET}           {C_CYAN}│{RESET}
{C_CYAN}│{RESET}  Inclinação    : {C_WHITE}{orbit.get('inclination_deg', 51.64):.2f}° ISS / Equatorial{RESET}            {C_CYAN}│ │{RESET}  Status de Ignição: {C_GREEN}{BOLD}PRONTO PARA DISPARO{RESET}             {C_CYAN}│{RESET}
{C_CYAN}└─────────────────────────────────────────────────────┘ └────────────────────────────────────────────────┘{RESET}
"""
    print(hud_content)


def menu():
    print(f"{C_CYAN}╔════════════════════════════════════════════════════════════════════════════════════════════════════════════╗{RESET}")
    print(f"{C_CYAN}║  {C_WHITE}{BOLD}[1]{RESET} {C_GREEN}{BOLD}DISPARAR CANHÃO ELETROMAGNÉTICO (Sequência de Lançamento Completa){RESET}                                  {C_CYAN}║{RESET}")
    print(f"{C_CYAN}║  {C_WHITE}{BOLD}[2]{RESET} INSPECIONAR OS 12 SEGMENTOS DE BOBINAS SUPERCONDUTORAS                                             {C_CYAN}║{RESET}")
    print(f"{C_CYAN}║  {C_WHITE}{BOLD}[3]{RESET} TROCAR MODO DE CARGA / ALVO ORBITAL                                                               {C_CYAN}║{RESET}")
    print(f"{C_CYAN}║  {C_WHITE}{BOLD}[4]{RESET} MODO SHOWCASE CONTÍNUO (Radar e Ciclos de Telemetria Automáticos)                                  {C_CYAN}║{RESET}")
    print(f"{C_CYAN}║  {C_WHITE}{BOLD}[S]{RESET} ALTERNAR SOM RETRO-SCI-FI                                                                          {C_CYAN}║{RESET}")
    print(f"{C_CYAN}║  {C_WHITE}{BOLD}[Q]{RESET} FECHAR CONSOLE                                                                                     {C_CYAN}║{RESET}")
    print(f"{C_CYAN}╚════════════════════════════════════════════════════════════════════════════════════════════════════════════╝{RESET}")


def progress_bar(current, total, width=40, fill_char="█", empty_char="░"):
    ratio = min(1.0, max(0.0, current / total))
    filled = int(ratio * width)
    return fill_char * filled + empty_char * (width - filled)


def launch_sequence(configs):
    global SOUND_ENABLED
    clear_screen()
    print_banner()

    print(f"\n{C_YELLOW}{BOLD}[SISTEMA] INICIANDO PROTOCOLO DE DISPARO ORBITAL DE ALTA ENERGIA...{RESET}\n")
    play_beep(800, 150)
    time.sleep(0.4)

    # 1. Carregamento dos Capacitores
    print(f"{C_CYAN}>>> FASE 1: ARMAZENAMENTO DE CARGA // BANCO DE CAPACITORES MARX (150 GJ){RESET}")
    for pct in range(0, 101, 5):
        energy = (pct / 100.0) * 150.0
        bar = progress_bar(pct, 100, width=45)
        sys.stdout.write(f"\r  {C_WHITE}Carga:{RESET} [{C_GREEN}{bar}{RESET}] {pct:3d}% ({energy:5.1f} GJ) | Fluxo Criogênico: 4.2K")
        sys.stdout.flush()
        if pct % 20 == 0:
            play_beep(400 + pct * 6, 40)
        time.sleep(0.04)
    print(f" {C_GREEN}[CARGA MÁXIMA ALCANÇADA]{RESET}\n")
    time.sleep(0.3)

    # 2. Despressurização e Alinhamento
    print(f"{C_CYAN}>>> FASE 2: SELAMENTO DO TUBO DE VÁCUO & LEVITAÇÃO MAGLEV DO SABOT{RESET}")
    for p in ["Injetando Hélio Supercrítico...", "Despressurizando Guia Tubular para 1.1e-4 Torr...", "Ativando Guiamento por Levitação Eletrodinâmica..."]:
        print(f"  {C_WHITE}↳ {p}{RESET}")
        play_beep(1200, 60)
        time.sleep(0.35)
    print(f"  {C_GREEN}✓ Alinhamento diamagnético confirmado com desvio < 0.02 mm.{RESET}\n")
    time.sleep(0.4)

    # 3. Contagem regressiva de ignição
    print(f"{C_YELLOW}{BOLD}>>> CONTAGEM FINAL DE SINCRONIZAÇÃO DAS BOBINAS:{RESET}")
    for countdown in [3, 2, 1]:
        print(f"  {C_RED}{BOLD}T - {countdown} SEGUNDOS...{RESET}")
        play_beep(880, 200)
        time.sleep(0.7)

    print(f"\n{C_RED}{BOLD}💥 [IGNIÇÃO MAGNÉTICA EM CASCATA ATIVADA - DISPARO!] 💥{RESET}\n")
    play_beep(1800, 350)
    time.sleep(0.4)

    # 4. Aceleração Tubular (Trilho de 8.5 km)
    print(f"{C_CYAN}>>> TELEMETRIA DE ACELERAÇÃO NO TRILHO (EXTENSÃO TOTAL: 8,500 METROS):{RESET}\n")
    
    rail_len = 8500.0
    steps = 45
    t_step = 0.03
    
    for i in range(steps + 1):
        progress = i / steps
        # Curva exponencial de aceleração
        pos = rail_len * (progress ** 1.8)
        vel = 8450.0 * (progress ** 1.35)
        mach = vel / 340.0
        g_force = 3800.0 * math.sin(progress * math.pi / 2) + 200.0
        temp_k = 298.15 + (1820.0 - 298.15) * (progress ** 2.2)
        coil_seg = min(12, int(progress * 12) + 1)
        tesla = 12.0 + 12.0 * (progress)

        # Barra do trilho com o projétil
        rail_width = 32
        bullet_idx = min(rail_width - 1, int(progress * (rail_width - 1)))
        rail_bar = ["="] * rail_width
        rail_bar[bullet_idx] = f"{C_YELLOW}►{C_CYAN}"
        rail_str = "".join(rail_bar)

        # Cor da temperatura
        if temp_k < 600:
            t_col = C_GREEN
        elif temp_k < 1200:
            t_col = C_YELLOW
        else:
            t_col = C_RED

        status_line = (
            f"\r  [{C_CYAN}{rail_str}{RESET}] "
            f"Pos: {C_WHITE}{pos:6.0f}m{RESET} | "
            f"Vel: {C_YELLOW}{vel:6.0f} m/s{RESET} ({C_WHITE}M{mach:4.1f}{RESET}) | "
            f"G: {C_ORANGE}{g_force:4.0f}G{RESET} | "
            f"Temp: {t_col}{temp_k:5.0f}K{RESET} | "
            f"Bobina: {C_BRIGHT_BLUE}#{coil_seg:02d} ({tesla:.1f}T){RESET}"
        )
        sys.stdout.write(status_line)
        sys.stdout.flush()

        if i % 6 == 0:
            play_beep(600 + int(vel / 10), 20)
        time.sleep(t_step)

    print(f"\n\n{C_GREEN}{BOLD}🚀 [RUPTURA DO FOCINHO!] O SABOT SAIU DA GUIA A 8,450 M/S (MACH 24.8)!{RESET}\n")
    play_beep(2200, 300)
    time.sleep(0.6)

    # 5. Ascensão Atmosférica e Trajetória
    print(f"{C_CYAN}>>> FASE 3: ASCENSÃO HIPERSÔNICA & TRANSPOSIÇÃO ATMOSFÉRICA:{RESET}")
    altitudes = [
        (10.0, "Troposfera (Macho 24 - Onda de choque de plasma detectada)"),
        (25.0, "Estratosfera (Separação dos 4 segmentos do Sabot magnético)"),
        (50.0, "Mesosfera (Desaceleração por arrasto: estabilizada por spin 120 RPM)"),
        (85.0, "Termosfera Inferior (Radiação térmica ablativa em declínio)"),
        (100.0, "LINHA DE KÁRMÁN ULTRAPASSADA (Payload em espaço orbital livre)"),
        (220.0, "Ascensão balística desimpedida rumo ao apogeu"),
        (398.5, "APOGEU ATINGIDO: 398.5 km (Iniciando queima de circularização)"),
    ]

    for alt_km, desc in altitudes:
        time.sleep(0.45)
        bar = progress_bar(alt_km, 400.0, width=28)
        col = C_YELLOW if alt_km < 100 else C_GREEN
        print(f"  [{col}{bar}{RESET}] {col}{alt_km:5.1f} km{RESET} ── {desc}")
        play_beep(900 + int(alt_km * 2.5), 50)

    time.sleep(0.6)
    print(f"\n{C_CYAN}>>> FASE 4: CIRCULARIZAÇÃO ORBITAL & CHECAGEM DE TELEMETRIA:{RESET}")
    print(f"  {C_WHITE}↳ Ignição dos micro-propulsores de bordo (Delta-V: 138.4 m/s)...{RESET}")
    play_beep(1400, 250)
    time.sleep(0.7)

    # Exibição do Radar de Órbita Final
    print(f"""
{C_CYAN}╔════════════════════════════════════════════════════════════════════════════════════════════════════════════╗
║                                 {C_GREEN}{BOLD}✓ INSERÇÃO ORBITAL CONFIRMADA COM SUCESSO!{RESET}{C_CYAN}                                 ║
╠════════════════════════════════════════════════════════════════════════════════════════════════════════════╣
║                                                                                                            ║
║                        {C_BRIGHT_BLUE}                .  *   .   *   .   *                               {C_CYAN}                 ║
║                        {C_BRIGHT_BLUE}            *       .   /═══════\\   .   *                          {C_CYAN}                 ║
║                        {C_BRIGHT_BLUE}          .       /                   \\       .                        {C_CYAN}                 ║
║                        {C_BRIGHT_BLUE}                 |    {C_CYAN}● TERRA (LEO){C_BRIGHT_BLUE}   |    {C_YELLOW}[■►] MDS-CUBE-800X{C_BRIGHT_BLUE}         {C_CYAN}                 ║
║                        {C_BRIGHT_BLUE}          .       \\                   /       .                        {C_CYAN}                 ║
║                        {C_BRIGHT_BLUE}            *       .   \\═══════/   .   *                          {C_CYAN}                 ║
║                        {C_BRIGHT_BLUE}                .  *   .   *   .   *                               {C_CYAN}                 ║
║                                                                                                            ║
║  {C_WHITE}• Apogeu Real     : {C_GREEN}401.2 km{RESET}{C_CYAN}              │  {C_WHITE}• Velocidade Orbital : {C_GREEN}7,672 m/s (27,619 km/h){RESET}{C_CYAN}         ║
║  {C_WHITE}• Perigeu Real    : {C_GREEN}383.8 km{RESET}{C_CYAN}              │  {C_WHITE}• Período Orbital    : {C_GREEN}92.4 minutos{RESET}{C_CYAN}                    ║
║  {C_WHITE}• Excentricidade  : {C_GREEN}0.0013 (Quase Circular){RESET}{C_CYAN}  │  {C_WHITE}• Integridade Carga  : {C_GREEN}100% NOMINAL{RESET}{C_CYAN}                    ║
║  {C_WHITE}• Telemetria Salva: {C_YELLOW}data/telemetry_sample.csv{RESET}{C_CYAN}│  {C_WHITE}• Status Missão      : {C_GREEN}{BOLD}SUCESSO OPERACIONAL{RESET}{C_CYAN}             ║
╚════════════════════════════════════════════════════════════════════════════════════════════════════════════╝{RESET}
""")
    play_beep(1046, 120)
    play_beep(1318, 120)
    play_beep(1568, 240)

    # Escreve atualização no CSV de telemetria para sincronizar com o projeto
    save_sim_telemetry()

    safe_input(f"\n{C_WHITE}Pressione {C_GREEN}[ENTER]{C_WHITE} para retornar ao centro de comando...{RESET}")


def save_sim_telemetry():
    """Gera dados de telemetria coerentes para o CSV."""
    telemetry_path = PROJECT_ROOT / "data" / "telemetry_sample.csv"
    try:
        with open(telemetry_path, "w", encoding="utf-8") as f:
            f.write("timestamp_s,position_x_m,velocity_x_m_s,acceleration_x_m_s2,temperature_k,solver_drift\n")
            for t in range(0, 85):
                t_sec = t * 0.02
                p_rel = t / 84.0
                pos = 8500.0 * (p_rel ** 1.8)
                vel = 8450.0 * (p_rel ** 1.35)
                acc = 3800.0 * math.sin(p_rel * math.pi / 2)
                temp = 298.15 + 1520.0 * (p_rel ** 2.2)
                drift = 1.2e-7 * p_rel
                f.write(f"{t_sec:.3f},{pos:.2f},{vel:.2f},{acc:.2f},{temp:.2f},{drift:.3e}\n")
    except Exception:
        pass


def inspect_coils(configs):
    clear_screen()
    print_banner()
    array_data = configs["array"]
    segments = array_data.get("magnetic_array", [])
    
    print(f"\n{C_CYAN}{BOLD}=== DIAGNÓSTICO DOS 12 SEGMENTOS MAGNÉTICOS DA GUIA TUBULAR (HDSCA-3) ==={RESET}\n")
    print(f"{C_DARK_GRAY}{'ID':<4} {'BOBINAS':<10} {'CAMPO MÁX':<15} {'DEFASAGEM':<15} {'REFRIGERAÇÃO':<25} {'INTEGRIDADE':<12}{RESET}")
    print(f"{C_CYAN}{'─'*85}{RESET}")

    if not segments:
        # Fallback de 12 segmentos caso o json esteja vazio
        segments = [{"segment_id": i, "coil_count": 100 + i*10, "max_field_strength_tesla": 12.0 + i, "phase_offset_rad": i*0.5, "cooling_status": "SUPERCONDUCTING_ACTIVE"} for i in range(1, 13)]

    for seg in segments:
        sid = seg.get("segment_id", 0)
        coils = seg.get("coil_count", 100)
        tesla = seg.get("max_field_strength_tesla", 12.5)
        phase = seg.get("phase_offset_rad", 0.0)
        cooling = seg.get("cooling_status", "ACTIVE")
        
        bar = progress_bar(tesla, 25.0, width=12)
        print(f"#{sid:<3d} {coils:<10d} {C_YELLOW}{tesla:4.1f} T{RESET} [{bar}] {phase:6.3f} rad      {C_GREEN}{cooling:<25}{RESET} {C_GREEN}NOMINAL{RESET}")
        play_beep(600 + sid * 40, 20)
        time.sleep(0.04)

    print(f"{C_CYAN}{'─'*85}{RESET}")
    print(f"{C_GREEN}✓ Todos os 12 segmentos operando em estado supercondutor (4.2 K, R=0 Ω).{RESET}")
    print(f"{C_GREEN}✓ Risco de 'Quench' térmico: < 0.001% para o ciclo atual.{RESET}\n")

    safe_input(f"{C_WHITE}Pressione {C_GREEN}[ENTER]{C_WHITE} para voltar ao menu...{RESET}")


def configure_payload(configs):
    clear_screen()
    print_banner()
    print(f"\n{C_CYAN}{BOLD}=== CONFIGURAÇÃO DO ARSENAL / CARGAS ÚTEIS HOMOLOGADAS ==={RESET}\n")
    
    options = [
        ("1", "MDS-CUBE-800X", "Satélite de Observação / Pod Científico", 900.0, 400.0),
        ("2", "THOR-ORBITAL-HE", "Cilindro Cinético de Tungstênio (Aeroestabilizado)", 1400.0, 320.0),
        ("3", "AURA-FUEL-TANK", "Módulo de Reabastecimento Criogênico para LEO", 2100.0, 450.0),
        ("4", "STAR-RELAY-ARRAY", "Constelação de Micro-Satélites de Comunicação", 650.0, 550.0),
    ]

    for opt, pid, desc, mass, alt in options:
        print(f"  {C_WHITE}[{opt}]{RESET} {C_YELLOW}{pid:<18}{RESET} | {desc:<45} | Massa: {C_GREEN}{mass:.0f} kg{RESET} | Apogeu: {C_CYAN}{alt:.0f} km{RESET}")

    choice = safe_input(f"\n{C_WHITE}Selecione a carga útil desejada [1-4] ou ENTER para manter atual: {RESET}").strip()
    
    for opt, pid, desc, mass, alt in options:
        if choice == opt:
            configs["payload"]["payload_id"] = pid
            configs["payload"]["class"] = desc
            configs["payload"]["mass_specs"]["total_mass_kg"] = mass
            configs["payload"]["target_orbit"]["apogee_alt_km"] = alt
            print(f"\n{C_GREEN}✓ Carga atualizada com sucesso para: {pid} ({mass:.0f} kg)!{RESET}")
            play_beep(1200, 100)
            time.sleep(0.8)
            return

    print(f"\n{C_DARK_GRAY}Nenhuma alteração realizada.{RESET}")
    time.sleep(0.5)


def showcase_mode(configs):
    clear_screen()
    print_banner()
    print(f"\n{C_YELLOW}{BOLD}>>> INICIANDO MODO SHOWCASE AUTOMÁTICO (RADAR & TELEMETRIA CONTÍNUA){RESET}")
    print(f"{C_DARK_GRAY}Pressione CTRL+C a qualquer momento para retornar ao menu principal.{RESET}\n")
    time.sleep(1)

    try:
        loop_count = 1
        while True:
            clear_screen()
            print_banner()
            print(f"{C_CYAN}[MODO SHOWCASE - CICLO #{loop_count:03d}] MONITORAMENTO DE VIGILÂNCIA DO CANHÃO ORBITAL{RESET}\n")
            
            # Gráfico de Radar Circular em ASCII animado
            for sweep in range(4):
                clear_screen()
                print_banner()
                radar_chars = ["/", "─", "\\", "|"]
                curr_sweep = radar_chars[sweep % len(radar_chars)]
                
                print(f"""
{C_CYAN}                   .---.
                 ./     \\.       {C_WHITE}ESTAÇÃO DE VARREDURA RADAR ALCÂNTARA{RESET}
                /    {C_GREEN}{curr_sweep}{C_CYAN}    \\      {C_DARK_GRAY}Status:{RESET} {C_GREEN}ONLINE & RASTREANDO ESPAÇO AÉREO{RESET}
               |   {C_YELLOW}●{C_CYAN}     |     {C_DARK_GRAY}Eco Alvo:{RESET} {C_YELLOW}Setor Equatorial 090° Azimute{RESET}
                \\        /      {C_DARK_GRAY}Bancos:{RESET} {C_GREEN}Carregados 100%{RESET}
                 '\\     /'
                   '---'
{RESET}""")
                time.sleep(0.25)
            
            print(f"{C_GREEN}>>> Telemetria de rotina operacional disparada com sucesso.{RESET}")
            save_sim_telemetry()
            loop_count += 1
            print(f"{C_DARK_GRAY}Aguardando próximo ciclo em 5 segundos... (CTRL+C para sair){RESET}")
            time.sleep(5)

    except KeyboardInterrupt:
        print(f"\n{C_YELLOW}[!] Modo Showcase interrompido pelo usuário.{RESET}")
        time.sleep(0.8)


def main():
    global SOUND_ENABLED
    configs = load_project_configs()

    if "--no-sound" in sys.argv:
        SOUND_ENABLED = False

    if "--launch" in sys.argv:
        launch_sequence(configs)
        return

    if "--showcase" in sys.argv:
        showcase_mode(configs)
        return

    while True:
        draw_hud(configs)
        menu()

        choice = safe_input(f"\n{C_WHITE}{BOLD}AEMDA-CONSOLE >> {RESET}").strip().lower()

        if choice == "1":
            launch_sequence(configs)
        elif choice == "2":
            inspect_coils(configs)
        elif choice == "3":
            configure_payload(configs)
        elif choice == "4":
            showcase_mode(configs)
        elif choice == "s":
            SOUND_ENABLED = not SOUND_ENABLED
            status = "ATIVADO" if SOUND_ENABLED else "DESATIVADO"
            print(f"\n{C_YELLOW}Som retro-sci-fi {status}!{RESET}")
            if SOUND_ENABLED:
                play_beep(1000, 100)
            time.sleep(0.6)
        elif choice in ["q", "exit", "sair"]:
            print(f"\n{C_CYAN}[SISTEMA] Encerrando interface de tiro do Mass Driver. Até logo!{RESET}\n")
            break
        else:
            print(f"\n{C_RED}[!] Comando não reconhecido. Digite uma das opções do menu.{RESET}")
            time.sleep(0.7)


if __name__ == "__main__":
    main()
