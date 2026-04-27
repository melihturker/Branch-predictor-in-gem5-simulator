import m5
from m5.objects import *
import argparse
import os
import shutil

# Argümanları tanımlama
parser = argparse.ArgumentParser(description="Gem5 Ozel Ongorucu Simulasyonu")
parser.add_argument("--program", type=str, required=True, help="Calistirilacak programin yolu")
parser.add_argument("--dosya_yolu", type=str, required=True, help="Cikti dizini")
parser.add_argument("--tablo_boyutu", type=int, default=1024, help="Sayac tablosu boyutu")
parser.add_argument("--gecmis_uzunlugu", type=int, default=3, help="Gecmis uzunlugu")
parser.add_argument("--sayac_bit_sayisi", type=int, default=2, help="Sayac bit sayisi")
parser.add_argument("--indeksleme_politikasi", type=str, default="GSHARE", help="GSHARE veya GSELECT")
parser.add_argument("--baslangic_durumu", type=str, default="ATLAMAZ", help="ATLAR veya ATLAMAZ")
parser.add_argument("--ongorucu", type=str, default="OZEL", help="OZEL, LOCAL veya TOURNAMENT")
args = parser.parse_args()

# CIKTI KLASORU AYARLAMA
# Klasör yoksa otomatik yarat (örn: ./cikti)
os.makedirs(args.dosya_yolu, exist_ok=True)
m5.core.setOutputDir(args.dosya_yolu)
m5.options.outdir = args.dosya_yolu

# Sistem oluşturma
system = System()
system.clk_domain = SrcClockDomain()
system.clk_domain.clock = '1GHz'
system.clk_domain.voltage_domain = VoltageDomain()

system.mem_mode = 'timing'
system.mem_ranges = [AddrRange('1GB')]

# İşlemci oluşturma (O3CPU)
system.cpu = O3CPU()

# 10 MİLYON BUYRUK (INSTRUCTION) LİMİTİ
system.cpu.max_insts_any_thread = 10000000

# Öngörücüyü bağlama
if args.ongorucu == "LOCAL":
    system.cpu.branchPred = LocalBP()
elif args.ongorucu == "TOURNAMENT":
    system.cpu.branchPred = TournamentBP()
else:
    system.cpu.branchPred = OzelOngorucu(
        tablo_boyutu=args.tablo_boyutu,
        gecmis_uzunlugu=args.gecmis_uzunlugu,
        sayac_bit_sayisi=args.sayac_bit_sayisi,
        indeksleme_politikasi=args.indeksleme_politikasi,
        baslangic_durumu=args.baslangic_durumu
    )

# Bellek sistemi yapılandırması
system.membus = SystemXBar()
system.cpu.icache_port = system.membus.cpu_side_ports
system.cpu.dcache_port = system.membus.cpu_side_ports

system.cpu.createInterruptController()
system.cpu.interrupts[0].pio = system.membus.mem_side_ports
system.cpu.interrupts[0].int_requestor = system.membus.cpu_side_ports
system.cpu.interrupts[0].int_responder = system.membus.mem_side_ports

system.system_port = system.membus.cpu_side_ports

# Bellek kontrolcüsü
system.mem_ctrl = MemCtrl()
system.mem_ctrl.dram = DDR4_2400_8x8()
system.mem_ctrl.dram.range = system.mem_ranges[0]
system.mem_ctrl.port = system.membus.mem_side_ports

# İş yükü ataması
system.workload = SEWorkload.init_compatible(args.program)
process = Process()
process.cmd = [args.program]
process.executable = args.program
system.cpu.workload = process
system.cpu.createThreads()

# Simülasyonu başlatma
root = Root(full_system=False, system=system)
m5.instantiate()

print(f"Simulasyon basliyor: {args.indeksleme_politikasi}")
exit_event = m5.simulate() 
print(f"Simulasyon tamamlandi. Sebep: {exit_event.getCause()}")

# DOSYAYI ZORLA YAZDIRMA (FLUSH)
m5.stats.dump()
