#ifndef __CPU_PRED_OZELONGORUCU_HH__
#define __CPU_PRED_OZELONGORUCU_HH__

#include <vector>
#include <string>
#include "cpu/pred/bpred_unit.hh"
#include "params/OzelOngorucu.hh"
#include "base/statistics.hh"

namespace gem5
{
namespace branch_prediction
{

class OzelOngorucu : public BPredUnit
{
  public:
    typedef OzelOngorucuParams Params;
    OzelOngorucu(const Params &params);

    virtual void uncondBranch(ThreadID tid, Addr pc, void * &bp_history);
    virtual bool lookup(ThreadID tid, Addr instPC, void * &bp_history);
    virtual void btbUpdate(ThreadID tid, Addr instPC, void * &bp_history);
    virtual void updateHistories(ThreadID tid, Addr pc, bool uncond, bool taken, Addr target, const StaticInstPtr & inst, void * &bp_history) override;
    virtual void update(ThreadID tid, Addr instPC, bool taken, void * &bp_history, bool squashed, const StaticInstPtr & inst, Addr corrTarget) override;
    virtual void squash(ThreadID tid, void * &bp_history) override;
    
    void regStats() override;

  private:
    inline unsigned getIndex(Addr pc);
    inline void updateCounter(unsigned index, bool taken);

    // Parametreler
    unsigned tablo_boyutu;
    unsigned gecmis_uzunlugu;
    unsigned sayac_bit_sayisi;
    std::string indeksleme_politikasi;
    std::string baslangic_durumu;

    // Mimari Yapılar
    std::vector<unsigned> sayacTablosu;
    unsigned genelGecmisYazmaci;
    unsigned sayacMaksimumDeger;

    // İstatistikler
    struct OzelOngorucuStats : public statistics::Group {
        OzelOngorucuStats(statistics::Group *parent);
        statistics::Scalar toplamDallanma;
        statistics::Scalar basariliOngoru;
        statistics::Scalar hataliOngoru;
        statistics::Formula ongoruBasarisiYuzdesi;
        statistics::Scalar guncellemeSayisi;
    } stats;
};

} // namespace branch_prediction
} // namespace gem5

#endif
