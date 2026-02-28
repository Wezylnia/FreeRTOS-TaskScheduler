# FreeRTOS 4-Seviyeli Öncelikli Görev Sıralayıcı (Scheduler) Simülasyonu

Bu proje, **2025-2026 Güz Yarıyılı İşletim Sistemleri Dersi** kapsamında; FreeRTOS çekirdeğinin görev zamanlama mantığını, PC (Linux/POSIX) ortamında simüle etmek amacıyla geliştirilmiştir.

Proje, gerçek zamanlı (Real-Time) ve kullanıcı (User) görevlerini yöneten **4 seviyeli bir öncelikli kuyruk yapısını** ve **Geri Beslemeli (Feedback) Görevlendirici** algoritmasını uygular.

## Proje Özellikleri ve Algoritma

Simülasyon, "Dağıtıcı" (Dispatcher) adı verilen ve aşağıdaki kurallara göre çalışan bir yapı üzerine kuruludur:

1. **Gerçek Zamanlı Görevler (Öncelik 0):**
   * **FCFS (First Come First Served)** mantığıyla çalışır.
   * En yüksek önceliğe sahiptir.
   * Tamamlanana kadar kesilmeden (non-preemptive) yürütülürler.

2. **Kullanıcı Görevleri (Öncelik 1, 2, 3):**
   * Üç seviyeli **Geri Beslemeli (Multi-level Feedback Queue)** yapısında çalışır.
   * **Zaman Kuantumu (q):** 1 saniyedir.
   * Bir görev 1 saniye çalışıp tamamlanmazsa, önceliği düşürülür (Örn: P1 -> P2).
   * Eğer tüm görevler en alt seviyeye (Öncelik 3) düşerse, **Round Robin (Çevrimsel)** algoritması devreye girer.


## Geliştirme Ortamı ve Derleyici Sürümleri

Bu proje, hem Linux hem de Windows platformları için test edilmiş olup, aşağıdaki derleyici sürümleri kullanılarak geliştirilmiştir:

### 1. Linux Ortamı (WSL)
Projenin hem Linux binary'si hem de Windows `.exe` dosyası (Cross-Compile yöntemiyle) bu ortamda üretilmiştir.
* **Linux Derleyicisi (GCC):** `gcc (GCC) 15.2.1 20251211`
* **Windows Cross Compiler (MinGW-w64):** `x86_64-w64-mingw32-gcc (GCC) 15.2.1 20250808`

### 2. Windows Ortamı (Yerel)
Alternatif olarak Windows üzerinde yerel derleme için kullanılan ortam:
* **Windows Derleyicisi (MSYS2):** `gcc (Rev2, Built by MSYS2 project) 14.2.0`

## Dosya Yapısı

Proje dizin yapısı aşağıdaki gibidir:

```text
FreeRTOS_PC_Scheduler/
├── bin/                 # Derlenmiş dosyalar
├── FreeRTOS/            # FreeRTOS çekirdek dosyaları
├── include/             # Proje başlık (.h) dosyaları
│   ├── common.h         
│   ├── FreeRTOSConfig.h 
│   ├── job_loader.h     
│   ├── job_queue.h      
│   ├── job_worker.h     
│   ├── scheduler.h      
│   └── xtask.h          
├── lib/                 # Harici kütüphaneler
├── src/                 # Kaynak (.c) kodları
│   ├── job_loader.c     
│   ├── job_queue.c      
│   ├── job_worker.c     
│   ├── main.c           
│   ├── scheduler.c      
│   └── xtask.c          
├── giris.txt            # Simülasyon giriş verisi
├── Makefile             # Derleme yapılandırması
└── README.md            # Proje dokümantasyonu
```

## Kurulum ve Derleme

Bu proje POSIX standartlarını kullanılarak hazırlanmıştır. Bu projeyi derlemek icin aşağıdaki adımlar kullanılabilir:

### Derleme Adımları

Proje dizininde terminali açın ve aşağıdaki komutu çalıştırın:

```bash
make # Linux/WSL Ortamı
mingw32-make # Windows Ortamı
```

Bu işlem sonucunda `freertos_sim` isimli çalıştırılabilir dosya oluşturulacaktır.

*Önceki derlemeleri temizlemek için:*
```bash
mingw32-make clean # Windows
make clean # Linux
```

## Çalıştırma

Simülasyonu başlatmak için oluşturulan programı ve görev listesini içeren metin dosyasını argüman olarak verin:

```bash
# Eger windows kullaniyorsaniz:
.\bin\windows\freertos_sim.exe .\giris.txt

#Eger linux/wsl kullaniyorsaniz:
./bin/linux/freertos_sim giris.txt 
```

### Giriş Dosyası Formatı (`giris.txt`)
Dosya her satırda bir görevi temsil eder ve format şu şekildedir:
`<varış zamanı>, <öncelik>, <görev süresi>`

Örnek:
```text
12, 0, 1  (12. saniyede gelen, Öncelik 0 (RT), 1 sn sürecek görev)
12, 1, 2  (12. saniyede gelen, Öncelik 1 (User), 2 sn sürecek görev)
13, 3, 6  (13. saniyede gelen, Öncelik 3 (User), 6 sn sürecek görev)
```

## Örnek Çıktı

Program çalıştığında terminalde görevlerin durumlarını ve renkli çıktılarını göreceksiniz. Örnek olarak ise olusturulan 'giris.txt' dosyasinin ciktisi:

![Simülasyon Çıktısı](ornek-cikti.png)

## Grup Üyeleri

* Emirhan Buldurucu   - B231210051 - 1A
* Emirhan Uzun        - B231210003 - 1A
* Furkan Anıl Özdemir - B231210063 - 1A
* Serhat Har          - G231210040 - 1B
* Yuşa Karapınar      - G231210070 - 2B
