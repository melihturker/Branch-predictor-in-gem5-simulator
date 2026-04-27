#include "cpu/pred/ozelongorucu.hh"
#include "base/intmath.hh"
#include "base/logging.hh"

namespace gem5
{
namespace branch_prediction
{

OzelOngorucu::OzelOngorucu(const Params &params)
    : BPredUnit(params),
      tablo_boyutu(params.tablo_boyutu),
      gecmis_uzunlugu(params.gecmis_uzunlugu),
      sayac_bit_sayisi(params.sayac_bit_sayisi),
      indeksleme_politikasi(params.indeksleme_politikasi),
      baslangic_durumu(params.baslangic_durumu),
      genelGecmisYazmaci(0),
      stats(this)
{
    // Sayaçların alabileceği maksimum değer (örn: 2 bit için 3)
    sayacMaksimumDeger = (1 << sayac_bit_sayisi) - 1;

    // Başlangıç durumunu ayarlama
    unsigned baslangicDegeri = 0;
    if (baslangic_durumu == "ATLAR") {
        baslangicDegeri = sayacMaksimumDeger; // Güçlü Atlar
    } else if (baslangic_durumu == "ATLAMAZ") {
        baslangicDegeri = 0; // Güçlü Atlamaz
    }

    // Sayaç tablosunu başlatma
    sayacTablosu.resize(tablo_boyutu, baslangicDegeri);
}

unsigned OzelOngorucu::getIndex(Addr pc)
{
    unsigned pc_kismi = (pc >> 2) & (tablo_boyutu - 1);
    unsigned gecmis_kismi = genelGecmisYazmaci & ((1 << gecmis_uzunlugu) - 1);

    if (indeksleme_politikasi == "GSHARE") {
        // GShare: Buyruk adresi ile geçmiş yazmacı XOR'lanır
        return (pc_kismi ^ gecmis_kismi) & (tablo_boyutu - 1);
    } else if (indeksleme_politikasi == "GSELECT") {
        // GSelect: Bit birleştirme (Concatenation)
        unsigned bit_kaydirma = floorLog2(tablo_boyutu) - gecmis_uzunlugu;
        return ((gecmis_kismi << bit_kaydirma) | (pc_kismi & ((1 << bit_kaydirma) - 1))) & (tablo_boyutu - 1);
    }
    return 0;
}

bool OzelOngorucu::lookup(ThreadID tid, Addr instPC, void * &bp_history)
{
    unsigned index = getIndex(instPC);
    unsigned sayacDegeri = sayacTablosu[index];
    
    // Yarıdan büyükse atlar (taken), küçük eşitse atlamaz (not taken)
    unsigned esik_degeri = sayacMaksimumDeger / 2;
    return (sayacDegeri > esik_degeri);
}

void OzelOngorucu::uncondBranch(ThreadID tid, Addr pc, void * &bp_history)
{
    // Koşulsuz dallanmalarda geçmiş yazmacı güncellenir
    genelGecmisYazmaci = ((genelGecmisYazmaci << 1) | 1) & ((1 << gecmis_uzunlugu) - 1);
}

void OzelOngorucu::updateHistories(ThreadID tid, Addr pc, bool uncond, bool taken, Addr target, const StaticInstPtr & inst, void * &bp_history)
{

}

void OzelOngorucu::update(ThreadID tid, Addr instPC, bool taken, void * &bp_history, bool squashed, const StaticInstPtr & inst, Addr corrTarget)
{
    if (squashed) return;

    stats.toplamDallanma++;
    stats.guncellemeSayisi++;

    unsigned index = getIndex(instPC);
    bool ongoru = lookup(tid, instPC, bp_history);

    if (ongoru == taken) {
        stats.basariliOngoru++;
    } else {
        stats.hataliOngoru++;
    }

    // Doygunluk sayacını güncelleme
    if (taken) {
        if (sayacTablosu[index] < sayacMaksimumDeger)
            sayacTablosu[index]++;
    } else {
        if (sayacTablosu[index] > 0)
            sayacTablosu[index]--;
    }

    // Genel Geçmiş Yazmacını güncelleme
    genelGecmisYazmaci = ((genelGecmisYazmaci << 1) | taken) & ((1 << gecmis_uzunlugu) - 1);
}

void OzelOngorucu::squash(ThreadID tid, void * &bp_history) 
{
    // Hatalı tahmin durumunda geçmişi onarmak istenirse bura kullanılır.
}

void OzelOngorucu::btbUpdate(ThreadID tid, Addr instPC, void * &bp_history) {}

OzelOngorucu::OzelOngorucuStats::OzelOngorucuStats(statistics::Group *parent)
    : statistics::Group(parent, "OzelOngorucu"),
      ADD_STAT(toplamDallanma, statistics::units::Count::get(), "Karsilasilan toplam dallanma buyrugu sayisi"),
      ADD_STAT(basariliOngoru, statistics::units::Count::get(), "Basarili tahmin edilen dallanma sayisi"),
      ADD_STAT(hataliOngoru, statistics::units::Count::get(), "Hatali tahmin edilen dallanma sayisi"),
      ADD_STAT(ongoruBasarisiYuzdesi, statistics::units::Ratio::get(), "Ongoru basarisi yuzdesi"),
      ADD_STAT(guncellemeSayisi, statistics::units::Count::get(), "Ongorucu sayac tablosunun guncellenme sayisi")
{
    ongoruBasarisiYuzdesi = (basariliOngoru / toplamDallanma) * 100;
}

void OzelOngorucu::regStats()
{
    BPredUnit::regStats();
}

} // namespace branch_prediction
} // namespace gem5
