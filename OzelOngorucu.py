from m5.params import *
from m5.objects.BranchPredictor import BranchPredictor

class OzelOngorucu(BranchPredictor):
    type = 'OzelOngorucu'
    cxx_header = "cpu/pred/ozelongorucu.hh"
    cxx_class = "gem5::branch_prediction::OzelOngorucu"

    # parametreler ve varsayılan değerleri
    tablo_boyutu = Param.Int(1024, "Sayaç tablosunun satır sayısı. Varsayılan: 1024")
    gecmis_uzunlugu = Param.Int(3, "Genel Geçmiş Yazmacının (GGY) bit cinsinden uzunluğu. Varsayılan: 3")
    sayac_bit_sayisi = Param.Int(2, "Doygunluk sayaçlarının bit sayısı. Varsayılan: 2")
    indeksleme_politikasi = Param.String("GSHARE", "İndeksleme politikası: GSHARE veya GSELECT")
    baslangic_durumu = Param.String("ATLAMAZ", "Başlangıç durumu: ATLAR veya ATLAMAZ")
