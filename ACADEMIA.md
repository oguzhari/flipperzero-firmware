# Academia · Flipper Zero

Bu dal resmî 1.5.1 sürümünden ayrıldı (`9e810dc399e027e48ce07751df72168abbb19065`). F7 donanımı içindir. Deneysel sürümdür. Derleme ve yazılım testleri fiziksel cihaz doğrulamasının yerini tutmaz.

## Kurulum

1. [Derlemeler](https://github.com/oguzhari/flipperzero-firmware/actions/workflows/academia.yml) sayfasında ilgili yeşil çalışmayı açın. İndirme için GitHub oturumu gerekir. **Artifacts** bölümündeki **academia-f7** arşivini indirin. Windows uygulaması isteğe bağlıdır.
2. ZIP dosyasını açın. İçindeki `.tgz` paketini açmayın. qFlipper ile dahili depolamayı yedekleyin. microSD içeriğini ayrıca bilgisayara kopyalayın. Yedek ile güncelleme paketini farklı klasörlerde tutun.
3. microSD takılıyken cihazı veri kablosuyla bağlayın. qFlipper içinde **Install from file** ile güncelleme `.tgz` dosyasını seçin. İşlem bitene kadar bağlantıyı kesmeyin. Uygulamalar da pakete dahil olduğu için yalnızca DFU dosyası yüklemeyin.
4. Ana menüde **Academia** ve **Beybik Mouse** satırlarını kontrol edin. Normal açılışta kısa bir karşılama ekranı gelir. PIN, hata ve özel başlangıç akışları önceliklidir.
5. Geri dönmek için qFlipper üzerinden resmî Release sürümünü veya [resmî 1.5.1](https://github.com/flipperdevices/flipperzero-firmware/releases/tag/1.5.1) güncelleme paketini kullanın. Yedekleri gerektiğinde geri yükleyin.

## Cihaz

Ana ekranda OK ile menüyü açın. Academia içinde yukarı/aşağı ile seçim, OK ile giriş ve Geri ile çıkış yapılır. Sunum, Beybik ve Ofis satırlarında sağ/sol USB ile Bluetooth arasında geçiş yapar. Mevcut Bluetooth Remote eşleştirmesi kullanılır. USB HID moduna geçmeden önce qFlipper ve Companion eşitlemesini kapatın. Uygulama başka bir uygulamayı açtığında Geri tuşu o uygulamanın menüsüne dönebilir.

| İşlev | Kullanım |
|---|---|
| Beybik Mouse | Ana menüdeki kısa yol USB içindir. Bluetooth için Academia içinden BT seçin. Yukarı/aşağı satır, sağ/sol değer değiştirir. OK başlatır veya durdurur. Varsayılan 10 sn, 1 bağıl hareket birimi, 30 dk. Tıklama yapmaz. Bağlantı kaybı algılanırsa durur. Ayarlar çıkışta USB ve BT için ayrı saklanır. |
| Sunum | Sol/sağ slayt değiştirir. OK sayacı başlatır veya duraklatır. Durmuşken yukarı/aşağı 5–90 dk seçer ve sayacı sıfırlar. Varsayılan 15 dk. 5, 2 ve 1 dakika kala bir, iki ve üç titreşim, bitişte uzun titreşim. Cihazın titreşim ayarına bağlıdır. |
| Gözlem | Girişte oturum açılır. Yukarı baş hareketi, aşağı vücut hareketi, sol konuşma, sağ öksürme, OK kesinti, Geri bitiş. Kayıtlar microSD üzerinde `academia/events.csv` dosyasına eklenir. Yazma hatasında kartı kontrol edin. |
| Derslik IR | Yerleşik Infrared uygulamasında Learn New Remote ile izinli cihazların kumanda tuşlarını öğretin, derslik adıyla kaydedin. Hazır derslik kodları yoktur. |
| NFC envanter | OK ile NFC açılır. Kendi envanter etiketinizi okuyup kısa bir adla kaydedin. Companion ile eşitledikten sonra son eşleşme görünür. |
| Proxmox | Son başarılı eşitlemenin tarihli özeti görünür. OK karttaki dosyayı tekrar okur. Canlı bağlantı kurmaz. |
| Ofis | Remote listesinin sonundaki F5–F8 seçenekleri Companion ön plandayken ilgili web profilini açar. Başka bir pencere öndeyse o pencere tuşu alır. |
| Çalışma | Sağ/sol ile Ders 45 dk, Odak 25 dk, Kongre 15 dk veya Mola 5 dk seçin. OK geri sayımı başlatır. Geri çıkış yapar. |

Academia ekranlarında stok fontla uyumlu Türkçe etiketler kullanılır. Orijinal uygulamaların iç ekranlarında İngilizce metinler kalır.

## Companion

**AcademiaCompanion-Windows** ZIP dosyasını açıp AcademiaCompanion.exe uygulamasını çalıştırın. Alternatif olarak bu dalın kökünde Python 3.11 veya 3.12, Tk ve pyserial 3.5 ile `python companion/academia.py` çalışır. Windows paketi imzasızdır.

- **Eşitleme** için cihaz kilidini açın, ana ekrana dönün, qFlipper'ı kapatın ve USB ile bağlayın. Otomatik seçim çalışmazsa cihazın COM numarasını girin. Eşitleme düğmesini kullanın.
- **Gözlemler** kullanıcı klasörünüzdeki Academia dizinine tarihli CSV olarak kopyalanır. Her kopya tüm geçmişi içerir. Karttaki dosya silinmez. `rtc_s` cihaz saatinden oturum başlangıcı, `start_tick` ilk sistem sayacı, `elapsed_ms` başlangıçtan itibaren geçen süre, `event` olay kodudur. Kayıt, kısa tuş bırakılınca işlenir. Gözlemci ve cihaz gecikmesi içerir. EEG/ERP tetikleyicisi olarak kullanmayın.
- **Envanter** için aynı dizindeki envanter.csv dosyasına kendi etiketinize ait bir satır ekleyin. Örnek satır `04AABB11,ILKO-42,Mikrofon,Studyo,Musait`. UID tekil olmalı. Kaydettiğiniz NFC dosyasının adını uzantısız yazın. Sadece envanter etiketlerini seçin. UID, yetkilendirme mekanizması değildir. Kartta son özet düz metindir.
- **Ofis** için profiller.json dosyasındaki listeleri HTTPS adresleriyle düzenleyin. Ders, Makale, Toplantı ve Tez anahtarlarını koruyun. Profil değişiklikleri bir sonraki kullanımda okunur.
- **Proxmox** isteğe bağlıdır. Bilgisayardaki uygulama sürecine `ACADEMIA_PVE_URL` (HTTPS taban adresi), `ACADEMIA_PVE_TOKEN` (yalnızca okuma yetkili, biçim `kullanici@realm!tokenadi=deger`) ve gerekiyorsa `ACADEMIA_PVE_CA` (PEM sertifika yolu) ortam değişkenlerini sağlayın. Yetki bilgisini repoya, CSV dosyasına veya cihaza yazmayın. Panel yalnızca erişilebilen kaynakların toplamını gösterir. VM sayısı konteynerleri de içerir. Disk yüzdesi düğümlerin kendi diskleri içindir.

## Fiziksel kabul kontrolü

Önce boş bir sunum ve örnek bir oturumla deneyin. USB ve BT modlarında slayt yönlerini, titreşimleri, Beybik durdurmayı ve yeniden bağlanınca durmaya devam ettiğini kontrol edin. Gözlemde beş tuşa sırayla basıp çıkın. CSV içinde start, beş olay ve end satırlarını kontrol edin. Gerçek araştırma verisi toplamadan önce SD yazımını ve gözlem zamanlarını pilot oturumda doğrulayın.
