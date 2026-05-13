# main.c - Detaylı Kod Açıklaması

## İçindekiler
1. [Genel Bakış](#genel-bakış)
2. [Include ve Global Değişkenler](#include-ve-global-değişkenler)
3. [Yardımcı Fonksiyonlar](#yardımcı-fonksiyonlar)
4. [Main Loop Yapısı](#main-loop-yapısı)
5. [Ekran Durumları](#ekran-durumları)
6. [Oyun Mantığı](#oyun-mantığı)
7. [Kamera Sistemi](#kamera-sistemi)
8. [Özet](#özet)

---

## Genel Bakış

**main.c** oyunun ana giriş noktasıdır. Burada:
- Oyun penceresini ve ses sistemini başlatır
- Tüm texture ve sound dosyalarını yükler
- Ekran durumlarını yönetir (Menü, Ayarlar, Oyun)
- Oyun döngüsünü (game loop) kontrol eder
- Fizik ve grafikleri günceller
- Oyuncunun progresini kaydeder

---

## Include ve Global Değişkenler

```c
#include "raylib.h"       // Grafik ve pencere yönetimi
#include "car.h"          // Araba yapısı
#include "terrain.h"      // Zemin ve oyun sistemi
#include "raymath.h"      // Matematik fonksiyonları
#include <math.h>         // Trigonometri vb.
#include <stdlib.h>       // malloc, free vb.
#include <stdio.h>        // Dosya ve printf
#include <time.h>         // Rastgele seed (srand)
```

### Sabitler
```c
ITEM_COUNT = 10              // Sahnede kaç koleksiyonabilir var
PARTICLE_COUNT = 96          // Kaç tane parçacık efekti
GOAL_DISTANCE = 20000.0f     // Oyunu kazanmak için gereken mesafe
```

### Oyun Durumları
```c
typedef enum {
    UI_MENU = 0,       // Ana menü
    UI_SETTINGS,       // Ayarlar ekranı
    UI_GAMEPLAY,       // Oyun ekranı
} ScreenState;
```

---

## Yardımcı Fonksiyonlar

### 1. LoadTextureWithFallback()
```c
static Texture2D LoadTextureWithFallback(const char* primaryPath, 
                                        const char* fallbackPath)
```
- **Amacı**: Birincil dosya bulunamazsa alternatif texture yüklemek
- **Örnek**: `LoadTextureWithFallback("assets/car.png", "car.png")`
- **Kullanım**: Asset varlığından emin olmak istiyorken (production/dev ortamları)

### 2. LoadSoundWithFallback()
```c
static Sound LoadSoundWithFallback(const char* primaryPath, 
                                   const char* fallbackPath)
```
- **Amacı**: Birincil ses dosyası yoksa alternatif yüklemek
- **Kullanım**: Coin, çarpışma, ramp sesleri için

### 3. ResetGame()
```c
static void ResetGame(Car* car, Collectible* items, int itemCount, 
                      int* coins, Particle* particles, int particleCount)
```
- **Amacı**: Oyunu başlangıç durumuna sıfırlamak
- **Yapıyor**:
  1. Arabayı başlangıç konumuna döner
  2. Zemin üretir (1000 nokta)
  3. Koleksiyonları yeniden yerleştirir
  4. Engelleri yeniden oluşturur
  5. Coin sayacını sıfırlar
  6. Parçacıkları temizler

### 4. ApplyFuelUpgradeToCar()
```c
static void ApplyFuelUpgradeToCar(SaveData* saveData)
```
- **Amacı**: Kayıtlı yakıt geliştirmesini arabanın başlangıç yakıtına uygulamak
- **Hesaplama**: `100 + (upgrade * 10)` → max 160 yakıt
- **Örnek**: upgrade=3 → başlangıç yakıtı = 130

### 5. ResetRunTimers()
```c
static void ResetRunTimers(float* timeRemaining, 
                          float* collectibleSpawnTimer)
```
- **Amacı**: Zamanlayıcıları yeni oyun için sıfırlamak
- **İşlemi**:
  - `timeRemaining = 30.0` (30 saniye)
  - `collectibleSpawnTimer = 0.0` (hemen koleksiyonlar yaratılabilir)

---

## Main Loop Yapısı

### Pencere ve Ses Başlatma
```c
InitWindow(1280, 720, "L300 Hill Climb");
SetTargetFPS(60);                    // 60 FPS
InitAudioDevice();                   // Ses sistemi
srand((unsigned int)time(NULL));     // Rastgele seed
```

### Kaynakları Yükle
```c
Texture2D carBody = LoadTextureWithFallback("assets/MisthubishiL300-Car.png", ...);
Texture2D wheelTex = LoadTextureWithFallback("assets/L300-Teker.png", ...);
Texture2D coinTex = LoadTextureWithFallback("assets/GoldCoin-10.png", ...);
Texture2D fuelTex = LoadTextureWithFallback("assets/Gasoline.png", ...);

Sound coinSound = LoadSoundWithFallback("assets/coin.wav", ...);
Sound crashSound = LoadSoundWithFallback("assets/mud.wav", ...);
Music music = LoadMusicWithFallback("assets/Redline_Ascent.mp3", ...);
```

### Ana Değişkenler
```c
int coins = 0;                    // Toplanan coin sayısı
float bestDistance = 0.0f;        // En iyi mesafe
GameState gameState = STATE_PLAYING;  // Oyun durumu
ScreenState screenState = UI_MENU;    // Ekran durumu
float timeRemaining = 30.0f;      // Kalan zaman (saniye)
float collectibleSpawnTimer = 0.0f;   // Koleksiyonları ne zaman yaratacak
float shakeTimer = 0.0f;          // Kamera sarsıntısı efekti
int volumeLevel = 100;            // Ses seviyesi (%)
```

---

## Ekran Durumları

### STATE_MENU (Menü Ekranı)

**Butonlar:**
- **PLAY**: Oyunu başlat
- **SETTINGS**: Ayarlar ekranına git
- **FUEL UPGRADE**: Yakıt geliştirmesini satın al (10 coin)
- **QUIT**: Oyundan çık

**Kısayollar:**
- ENTER veya SPACE: PLAY
- Fare: Buton tıklaması

**Gösterilen Bilgiler:**
- Biriktirilen coin sayısı
- Yakıt geliştirme seviyesi
- En iyi mesafe ve coin rekordu

### UI_SETTINGS (Ayarlar Ekranı)

**Butonlar:**
- **RESOLUTION**: Ekran çözünürlüğü değiştir (800x600, 1280x720, 1920x1080)
- **VOLUME**: Ses seviyesi (0%, 25%, 50%, 75%, 100%)
- **BACK TO MENU**: Menüye dön

**Ayrıca Her Zaman:**
- **SOUND: ON/OFF** (sağ üstte)

### UI_GAMEPLAY (Oyun Ekranı)

**Durum 1: STATE_PLAYING (Oynuyor)**
- Oyuncu kontrol ediyor (sağ/sol ok tuşları)
- Fizik hesaplaması çalışıyor
- Koleksiyonlar yaratılıyor
- Zaman azalıyor
- Ekranda HUD gösteriliyor

**Durum 2: STATE_PAUSED (Duraklatılmış)**
- Oyun durdurulmuş
- "PAUSED" yazısı ekranda
- Butonlar: RESTART, MAIN MENU
- Devam etmek: P tuşu

**Durum 3: STATE_GAME_OVER (Oyun Bitti)**
- "STALLED" yazısı ekranda (durmuş)
- Butonlar: RESTART, MAIN MENU
- Sebepleri:
  - Zaman bitti (`timeRemaining <= 0`)
  - Araba döndü (`CarIsFlipped`)
  - Yakıt bitti ve yavaş (`fuel <= 0 && speed < 8`)
  - Araba çok aşağı düştü (`car.pos.y > 1400`)

**Durum 4: STATE_WIN (Kazandı)**
- "YOU WIN" yazısı (sarı renginde)
- Hedef mesafeye ulaştı (`distance >= GOAL_DISTANCE`)

---

## Oyun Mantığı

### Koleksiyonları Yönetme
```c
if (collectibleSpawnTimer >= 6.0f) {
    // Her 6 saniyede bir yeni koleksiyonlar yaratılır
    bool preferTime = ((collectibleSpawnCycle % 2) == 0);
    
    if (SpawnTimedCollectible(items, ITEM_COUNT, car.pos.x, preferTime)) {
        collectibleSpawnCycle++;      // Bir sonraki çevrim
        collectibleSpawnTimer = 0.0f; // Zamanlayıcıyı sıfırla
    }
}
```
- **Mantık**: 
  - Çift döngülerde (0, 2, 4...) TIME eşyası tercih edilir
  - Tek döngülerde (1, 3, 5...) rastgele COIN/FUEL
  - 6 saniye aralıkla yaratılır

### Koleksiyonları Toplanması
```c
int collectedCoins = HandleCollectibles(&car, items, ITEM_COUNT, 
                                        particles, PARTICLE_COUNT, 
                                        saveData.soundEnabled, 
                                        coinSound, rampSound, 
                                        &timeRemaining);
coins += collectedCoins;
saveData.savedCoins += collectedCoins;
```
- Toplanma otomatik (çarpışma algılanırsa)
- Coin, yakıt ve zaman efektleri uygulanır
- Progres kaydedilir

### Engeller ile Çarpışma
```c
if (ApplyObstacles(&car)) {
    shakeTimer = 0.14f;        // Kamera sarsıntısı
    shakePower = 8.0f;         // Sarsıntı şiddeti
    SpawnDust(...);            // Toz efekti
    if (saveData.soundEnabled) PlaySound(crashSound);  // Ses
}
```
- Kayalara çarpma sarsıntı efekti yapıyor
- Toz parçacıkları oluşturuluyor

### Parçacık Efektleri
```c
if (CarIsGrounded(&car)) {
    float speed = GetCarAverageSpeed(&car);
    if (speed > 6.0f) {
        // Araç hızlı gidiyorsa zemin tözü
        SpawnDust(particles, PARTICLE_COUNT, dustPos, 2, 
                  (Color){ 120, 96, 72, 255 });
    }
}
```

### Mesafe ve Rekor Takibi
```c
float distance = fmaxf(0.0f, car.pos.x - car.startpos.x);
if (distance > bestDistance) bestDistance = distance;
if (coins > saveData.bestCoins) saveData.bestCoins = coins;
if (bestDistance > saveData.bestDistance) saveData.bestDistance = bestDistance;
```

### Oyun Sonu Koşulları
```c
if (CarIsFlipped(&car)) {
    gameState = STATE_GAME_OVER;  // Araba döndü
}
if ((car.fuel <= 0.0f && avgSpeed < 8.0f && CarIsGrounded(&car)) 
    || car.pos.y > 1400.0f) {
    gameState = STATE_GAME_OVER;  // Yakıt bitti veya çok aşağı düştü
}
if (distance >= GOAL_DISTANCE) {
    gameState = STATE_WIN;  // Hedef ulaşıldı
}
```

### Tuş Bağlamaları
```c
// İçinde oyun (Gameplay)
KEY_RIGHT / KEY_LEFT   → İleri/Geri
KEY_LEFT_SHIFT         → Turbo
KEY_P / KEY_ESCAPE     → Pause
KEY_R                  → Restart
KEY_M                  → Ses aç/kapat

// Menülerde
ENTER / SPACE          → PLAY
ESCAPE                 → Geri dön
```

---

## Kamera Sistemi

### Kamera Pozisyonu
```c
camera.offset = (Vector2){ screenWidth / 2.0f, screenHeight / 2.0f + 100.0f };
camera.target = Vector2Lerp(camera.target, car.pos, 0.09f);
```
- **offset**: Ekranda kamera konumu (ortasından biraz aşağı)
- **target**: Takip edilen nokta (araba)
- **0.09f**: Kamera takip yumuşatması (0 = sürekli, 1 = anlık)

### Dinamik Zoom
```c
float avgSpeed = GetCarAverageSpeed(&car);
float zoomTarget = 1.0f - ClampFloat(avgSpeed / 700.0f, 0.0f, 0.10f);
camera.zoom = camera.zoom + (zoomTarget - camera.zoom) * 0.05f;
```
- **Mantık**: Hız arttıkça zoom uzaklaşır (dramatik görünüm)
- **Max zoom out**: 0.9x (10% uzaklaşma)
- **0.05f**: Zoom değişimi yumuşatması

### Kamera Sarsıntısı (Screen Shake)
```c
if (shakeTimer > 0.0f) {
    shakeTimer -= dt;
    camera.offset.x = screenWidth / 2.0f + RandomFloatRange(-shakePower, shakePower);
    camera.offset.y = screenHeight / 2.0f + 100.0f + RandomFloatRange(-shakePower, shakePower);
}
```
- **Tetikleme**: Engelle çarpışma
- **shakeTimer = 0.14s**: 0.14 saniye sarsılır
- **shakePower = 8.0f**: ±8 pixel değişim

---

## Veri Tasarrufu

### Oyun Sonunda
```c
SaveSaveData(&saveData);
```

### Kaydedilen Veriler
```c
struct SaveData {
    float bestDistance;    // En iyi mesafe
    int bestCoins;         // En iyi coin toplama
    int savedCoins;        // Biriktirilen coin
    int fuelUpgrade;       // Yakıt seviyesi (0-6)
    bool soundEnabled;     // Ses açık mı?
};
```

### Dosya Formatı (savegame.txt)
```
20150.50 450 1 75 3
|        |   | |  |
|        |   | |  └─ Fuel upgrade level
|        |   | └──── Saved coins (para biriktirmesi)
|        |   └────── Sound enabled (1=yes, 0=no)
|        └────────── Best coins in one run
└─────────────────── Best distance
```

---

## Özet: Ana Akış

1. **Başlangıç** (main başı)
   - Pencere ve ses sistemi başlat
   - Textureları yükle
   - Kaydedilmiş veriler yükle

2. **Menü Döngüsü**
   - Butonları göster
   - Tıklamaları bekle
   - Ayarlar veya oyun başlama

3. **Oyun Döngüsü** (60 FPS)
   - Input kontrol et (tuşlar)
   - Fizik güncelle
   - Koleksiyonlar kontrol et
   - Engeller kontrol et
   - Kamera takip et
   - Görüntü çiz

4. **Oyun Sonunda**
   - Progres kaydet
   - Menüye dön veya quit

5. **Kapatma**
   - Kaynakları serbest bırak
   - Pencereyi kapat

---

## Teknik Detaylar

### Renderlerim Sırası
```c
1. DrawBackground()           // Gökyüzü, bulutlar, dağlar
2. BeginMode2D()              // Dünya koordinatlarına geç
   - DrawTerrain()            // Zemin
   - DrawObstacles()          // Engeller
   - DrawParticles()          // Parçacık efektleri
   - DrawCollectibleAtWorld() // Koleksiyonlar
   - DrawCarTexture()         // Araba
   - DrawGameOverlay()        // Duraklatma/Oyun bitti ekranları
3. EndMode2D()                // Normal koordinatlara dön
4. DrawHud()                  // Yakıt, zaman, mesafe, vb.
5. DrawFPS()                  // FPS sayacı
```

### Performans Notları
- 96 parçacık → Toz efektleri
- 10 koleksiyonabilir → Dinamik spawning
- 30 engel → Kayalar
- 1000 zemin noktası → Ayrıntılı topografi
- 60 FPS hedefi → Pürüzsüz oyun

### Bellek Yönetimi
```c
items = (Collectible*)calloc(ITEM_COUNT, sizeof(Collectible));
particles = (Particle*)calloc(PARTICLE_COUNT, sizeof(Particle));
// ... oyun devam eder ...
free(items);
free(particles);
```

