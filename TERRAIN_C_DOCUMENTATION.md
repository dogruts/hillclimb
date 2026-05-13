# terrain.c - Detaylı Kod Açıklaması

## İçindekiler
1. [Genel Bakış](#genel-bakış)
2. [Include ve Global Değişkenler](#include-ve-global-değişkenler)
3. [Fonksiyonlar](#fonksiyonlar)
   - [Yardımcı Fonksiyonlar](#yardımcı-fonksiyonlar)
   - [Veri Kayıt Fonksiyonları](#veri-kayıt-fonksiyonları)
   - [Parçacık Sistemi](#parçacık-sistemi)
   - [Koleksiyonlar (Coins, Fuel, Time)](#koleksiyonlar)
   - [UI Fonksiyonları](#ui-fonksiyonları)
   - [Ses Yönetimi](#ses-yönetimi)
   - [Grafik Çizimi](#grafik-çizimi)
   - [Zemin Üretimi ve Fiziği](#zemin-üretimi-ve-fiziği)
   - [Engeller (Obstacles)](#engeller-obstacles)

---

## Genel Bakış

**terrain.c** bir Hill Climb Racing oyununun zemin (terrain) sistemini ve genel oyun mantığını yönetir. Dosya şunları yapıyor:

- **Zemin oluşturma**: Sinüs dalgaları kullanarak rastgele tepeler oluşturuyor
- **Parçacık sistemi**: Toz ve patlama efektleri oluşturuyor
- **Koleksiyonlar**: Madeni paralar, yakıt ve zaman bonus'u toplanabilir eşyalarını yönetiyor
- **Engeller**: Kayalar ve diğer fiziksel engelleri yerleştiriyor ve çarpışmayı kontrol ediyor
- **UI ve Sesler**: Menü, HUD, butonlar ve ses efektlerini yönetiyor
- **Oyun durumu**: Başlık ekranı, oynama, duraklatma ve oyun sonu durumlarını kontrol ediyor
- **Veri tasarrufu**: Oyuncunun en iyi mesafesi, coin sayısı vb. kaydediyor

---

## Include ve Global Değişkenler

```c
#include "terrain.h"      // Başlık dosyası (tanımlar ve dış değişkenler)
#include "car.h"          // Araba yapısı ve sabitler
#include "raymath.h"      // Raylib matematik fonksiyonları
#include <math.h>         // C matematik kitaplığı (sin, cos vb.)
#include <stdio.h>        // Dosya I/O
#include <stdlib.h>       // malloc, rand vb.
```

### Global Değişkenler

```c
Vector2  terrainPoints[MAX_POINTS];   // Zemin yükseklik noktaları (x, y)
int      terrainCount = 0;            // Kaç tane zemin noktamız var
Obstacle obstacles[MAX_OBSTACLES];    // Kaya engelleri dizisi
int      obstacleCount = 0;           // Kaç tane engel var
```

---

## Fonksiyonlar

### Yardımcı Fonksiyonlar

#### 1. `ClampFloat(float value, float minValue, float maxValue)`
```c
float ClampFloat(float value, float minValue, float maxValue) {
    if (value < minValue) return minValue;
    if (value > maxValue) return maxValue;
    return value;
}
```
- **Amacı**: Bir sayıyı minimum ve maksimum değer arasında tutmak
- **Örnek**: `ClampFloat(150, 0, 100)` → `100` döndürür
- **Kullanım**: Yakıt, zaman, hız vb. sınırlanması gereken değerler için

#### 2. `RandomFloatRange(float minValue, float maxValue)`
```c
float RandomFloatRange(float minValue, float maxValue) {
    return minValue + ((float)rand() / (float)RAND_MAX) * (maxValue - minValue);
}
```
- **Amacı**: İki değer arasında rastgele bir float üretmek
- **Örnek**: `RandomFloatRange(10, 20)` → 10 ile 20 arasında rastgele sayı
- **Kullanım**: Engelleri, parçacıkları ve eşyaları rastgele yerleştirmek için

#### 3. `PointInRect(Vector2 point, Rectangle rect)`
```c
static bool PointInRect(Vector2 point, Rectangle rect) {
    return point.x >= rect.x && point.x <= rect.x + rect.width &&
           point.y >= rect.y && point.y <= rect.y + rect.height;
}
```
- **Amacı**: Bir noktanın dikdörtgen içinde olup olmadığını kontrol etmek
- **Kullanım**: Buton tıklamalarını tespit etmek için

---

### Veri Kayıt Fonksiyonları

#### 4. `LoadSaveData(SaveData* data)`
```c
void LoadSaveData(SaveData* data) {
    // Başlangıçta sıfır değerler
    data->bestDistance = 0.0f;
    data->bestCoins = 0;
    data->savedCoins = 0;
    data->fuelUpgrade = 0;
    data->soundEnabled = true;

    // savegame.txt dosyasını açmaya çalış
    FILE* file = fopen("savegame.txt", "r");
    if (!file) return;  // Dosya yoksa, başlangıç değerleriyle devam et

    // Dosyadan oku: en iyi mesafe, en iyi coin, ses vb.
    float bestDistance = 0.0f;
    int bestCoins = 0;
    int soundEnabled = 1;
    int savedCoins = 0;
    int fuelUpgrade = 0;
    int readCount = fscanf(file, "%f %d %d %d %d", 
                           &bestDistance, &bestCoins, &soundEnabled, 
                           &savedCoins, &fuelUpgrade);
    
    // Eğer yeni format okundu (5 değer)
    if (readCount == 5) {
        data->bestDistance = bestDistance;
        data->bestCoins = bestCoins;
        data->soundEnabled = soundEnabled != 0;
        data->savedCoins = savedCoins;
        data->fuelUpgrade = fuelUpgrade;
    } else {
        // Eski format (3 değer) için fallback
        rewind(file);
        if (fscanf(file, "%f %d %d", &bestDistance, &bestCoins, &soundEnabled) == 3) {
            data->bestDistance = bestDistance;
            data->bestCoins = bestCoins;
            data->soundEnabled = soundEnabled != 0;
        }
    }

    fclose(file);
}
```
- **Amacı**: Oyuncunun önceki progresini yüklemek (savegame.txt'ten)
- **Yükler**: 
  - `bestDistance`: En iyi mesafe kaydı
  - `bestCoins`: En iyi para kazanç
  - `soundEnabled`: Ses açık mı?
  - `savedCoins`: Biriktirilen para
  - `fuelUpgrade`: Yakıt geliştirmesi

#### 5. `SaveSaveData(const SaveData* data)`
```c
void SaveSaveData(const SaveData* data) {
    FILE* file = fopen("savegame.txt", "w");
    if (!file) return;

    fprintf(file, "%.2f %d %d %d %d\n", 
            data->bestDistance,          // En iyi mesafe
            data->bestCoins,             // En iyi coin
            data->soundEnabled ? 1 : 0,  // Ses açık mı? (1 veya 0)
            data->savedCoins,            // Biriktirilen coin
            data->fuelUpgrade);          // Yakıt geliştirmesi
    fclose(file);
}
```
- **Amacı**: Oyunun progresini dosyaya kaydetmek
- **Zaman**: Oyun her bittiğinde çağrılır

---

### Parçacık Sistemi

#### 6. `ResetParticles(Particle* particles, int count)`
```c
void ResetParticles(Particle* particles, int count) {
    for (int i = 0; i < count; i++) 
        particles[i].life = 0.0f;  // Tüm parçacıkları "ölü" yap
}
```
- **Amacı**: Oyunun başında parçacık efektlerini temizlemek

#### 7. `SpawnDust(Particle* particles, int count, Vector2 origin, int amount, Color color)`
```c
void SpawnDust(Particle* particles, int count, Vector2 origin, 
               int amount, Color color) {
    for (int i = 0; i < amount; i++) {  // İstenen sayıda parçacık yarat
        for (int p = 0; p < count; p++) {
            if (particles[p].life > 0.0f) continue;  // Canlı olanı atla
            
            // Yeni parçacığı ayarla
            particles[p].pos = origin;
            particles[p].vel = (Vector2){ 
                RandomFloatRange(-25.0f, 25.0f),    // Rasgele x hızı
                RandomFloatRange(-55.0f, -10.0f)    // Yukarıya uçan hız
            };
            particles[p].life = RandomFloatRange(0.18f, 0.65f);  // Kaç saniye yaşayacak
            particles[p].size = RandomFloatRange(3.0f, 8.0f);    // Parçacık boyutu
            particles[p].color = color;                          // Rengi
            break;  // Bu parçacığı atadığımız için çık
        }
    }
}
```
- **Amacı**: Eşya toplandığında (coin, yakıt) toz efekti oluşturmak
- **Görünüş**: Rengarenk parçacıklar havaya fışkırır

#### 8. `UpdateParticles(Particle* particles, int count)`
```c
void UpdateParticles(Particle* particles, int count) {
    float dt = GetFrameTime();  // Bu frame'in süresi (genelde 0.016 sn)
    
    for (int i = 0; i < count; i++) {
        if (particles[i].life <= 0.0f) continue;  // Ölü parçacığı atla
        
        particles[i].life -= dt;              // Yaşam süresini azalt
        particles[i].vel.y += 180.0f * dt;    // Yerçekimi uygulanır (aşağı düşer)
        particles[i].pos = Vector2Add(        // Pozisyonu hızla güncelle
            particles[i].pos, 
            Vector2Scale(particles[i].vel, dt * 60.0f)
        );
        particles[i].vel = Vector2Scale(particles[i].vel, 0.98f);  // Hava direnci
    }
}
```
- **Amacı**: Her frame'de parçacıkları hareket ettirmek

#### 9. `DrawParticles(const Particle* particles, int count)`
```c
void DrawParticles(const Particle* particles, int count) {
    for (int i = 0; i < count; i++) {
        if (particles[i].life <= 0.0f) continue;
        
        Color c = particles[i].color;
        // Parçacık yaşlandıkça saydam hale gelir (fade out)
        c.a = (unsigned char)(255.0f * ClampFloat(particles[i].life / 0.65f, 0.0f, 1.0f));
        
        DrawCircleV(particles[i].pos, particles[i].size, c);
    }
}
```
- **Amacı**: Parçacıkları ekranda çizmek
- **Efekt**: Yaşlandıkça solup gidiyor (fade out efekti)

---

### Koleksiyonlar (Coins, Fuel, Time)

#### 10. `SpawnItems(Collectible* items, int count)`
```c
void SpawnItems(Collectible* items, int count) {
    for (int i = 0; i < count; i++) {
        items[i].pos.x  = 800 + i * 1200;           // X pozisyonu (1200 unit aralık)
        items[i].pos.y  = GetTerrainY(items[i].pos.x) - 50;  // Zemin üzerinde 50 unit üste
        items[i].type   = (i % 3 == 0) ? FUEL : COIN;        // Her 3'ün bir tanesi FUEL, diğerleri COIN
        items[i].active = true;                               // Aktif yap
    }
}
```
- **Amacı**: Oyunun başında eşyaları zemin üzerine yerleştirmek
- **Deseni**: Fuel-Coin-Coin-Fuel-Coin-Coin-... şeklinde tekrarlı

#### 11. `SpawnTimedCollectible(Collectible* items, int itemCount, float carX, bool preferTime)`
```c
bool SpawnTimedCollectible(Collectible* items, int itemCount, 
                           float carX, bool preferTime) {
    // Boş bir slot ara
    int slot = -1;
    for (int i = 0; i < itemCount; i++) {
        if (!items[i].active) {
            slot = i;
            break;
        }
    }

    // Boş slot yoksa, arabanın arkasında en uzak eşyayı geri dönüştür
    if (slot < 0) {
        int recycleIndex = -1;
        float recycleX = carX - 1200.0f;
        
        for (int i = 0; i < itemCount; i++) {
            if (!items[i].active) continue;
            if (items[i].pos.x < recycleX) {
                recycleX = items[i].pos.x;
                recycleIndex = i;
            }
        }
        slot = recycleIndex;
    }

    if (slot < 0) return false;

    // Yeni eşya türünü belirle
    CollectibleType type = preferTime ? TIME : ((rand() % 5 == 0) ? FUEL : COIN);
    
    // Arabanın ilerisine yerleştir (900-1500 unit ilerde)
    float spawnX = carX + RandomFloatRange(900.0f, 1500.0f);
    float spawnY = GetTerrainY(spawnX) - ((type == FUEL) ? 52.0f : (type == TIME ? 50.0f : 48.0f));

    items[slot].type = type;
    items[slot].pos = (Vector2){ spawnX, spawnY };
    items[slot].active = true;
    return true;
}
```
- **Amacı**: Oyun sırasında arabanın önüne dinamik olarak eşya yerleştirmek
- **Mantık**: Arabanın 900-1500 unit ilerisine eşya spawnlar, eski eşyaları geri dönüştürür

#### 12. `HandleCollectibles(Car* car, Collectible* items, int itemCount, ...)`
```c
int HandleCollectibles(Car* car, Collectible* items, int itemCount, 
                       Particle* particles, int particleCount, 
                       bool soundEnabled, Sound coinSound, Sound fuelSound, 
                       float* timeRemaining) {
    int collectedCoins = 0;

    for (int i = 0; i < itemCount; i++) {
        if (!items[i].active) continue;

        // Koleksiyonun türüne göre pickup radius'u ayarla
        float pickupRadius = (items[i].type == FUEL) ? 26.0f : 
                            ((items[i].type == TIME) ? 24.0f : 24.0f);
        
        // Arabanın tekerleğiyle çarpışma kontrolü (radius = 55)
        if (!CheckCollisionCircles(car->pos, 55, items[i].pos, pickupRadius)) 
            continue;

        // Eşya toplandı
        items[i].active = false;
        
        // Toz efekti oluştur (rengini türüne göre ayarla)
        Color effectColor = (items[i].type == FUEL) ? (Color){ 255, 210, 90, 255 } :
                           (items[i].type == TIME) ? (Color){ 90, 220, 255, 255 } :
                           (Color){ 255, 235, 110, 255 };
        SpawnDust(particles, particleCount, items[i].pos, 8, effectColor);

        // Türüne göre etki
        if (items[i].type == COIN) {
            collectedCoins++;  // Sayıcıyı artır
            if (soundEnabled) PlaySound(coinSound);  // Ses çal
        } 
        else if (items[i].type == FUEL) {
            car->fuel = fminf(car->fuel + 30.0f, 100.0f);  // Yakıt ekle (max 100)
            if (soundEnabled) PlaySound(fuelSound);
        } 
        else {  // TIME tipi
            if (timeRemaining != NULL) 
                *timeRemaining = fminf(*timeRemaining + 15.0f, 99.0f);  // Zaman ekle
            if (soundEnabled) PlaySound(coinSound);
        }
    }

    return collectedCoins;  // Bu frame'de kaç coin toplandığını döndür
}
```
- **Amacı**: Arabanın eşyalara çarpmasını kontrol etmek ve etki uygulamak
- **Etkileri**:
  - **COIN**: Puan artar, ses çalar
  - **FUEL**: Yakıt 30 unit artar (max 100)
  - **TIME**: Kalan zaman 15 saniye artar (max 99)

#### 13. `DrawCollectibleAtWorld(Collectible item, Texture2D coinTex, Texture2D fuelTex)`
```c
void DrawCollectibleAtWorld(Collectible item, Texture2D coinTex, Texture2D fuelTex) {
    if (!item.active) return;

    if (item.type == TIME) {
        // TIME: Mavi çember + "T" harfi
        DrawCircleV(item.pos, 24.0f, (Color){ 90, 220, 255, 255 });
        DrawCircleLines((int)item.pos.x, (int)item.pos.y, 24.0f, WHITE);
        DrawText("T", (int)item.pos.x - 6, (int)item.pos.y - 12, 20, DARKBLUE);
        return;
    }

    // COIN ve FUEL: Texture çizimi
    float sz = (item.type == FUEL) ? 56.0f : 64.0f;  // Yakıt daha küçük
    Texture2D tex = (item.type == FUEL) ? fuelTex : coinTex;
    Rectangle src = { 0, 0, (float)tex.width, (float)tex.height };
    Rectangle dest = { item.pos.x - sz / 2.0f, item.pos.y - sz / 2.0f, sz, sz };
    DrawTexturePro(tex, src, dest, (Vector2){ 0, 0 }, 0.0f, WHITE);
}
```
- **Amacı**: Eşyaları dünyada görselleştirmek
- **Görünüş**:
  - **COIN**: Sarı daire (texture) - 64x64 pixel
  - **FUEL**: Turuncu daire (texture) - 56x56 pixel
  - **TIME**: Mavi çember + "T" harfi - 48 pixel radius

---

### UI Fonksiyonları

#### 14. `PointInRect(Vector2 point, Rectangle rect)`
(Daha önce gösterildi)

#### 15. `ButtonPressed(UiButton button)`
```c
bool ButtonPressed(UiButton button) {
    return IsMouseButtonPressed(MOUSE_LEFT_BUTTON) && 
           PointInRect(GetMousePosition(), button.rect);
}
```
- **Amacı**: Farenin buton üzerine tıklanıp tıklanmadığını kontrol etmek
- **Geriye döndürür**: `true` eğer tıklandıysa

#### 16. `DrawButton(UiButton button, Color bg, Color fg)`
```c
void DrawButton(UiButton button, Color bg, Color fg) {
    // Arka plan çerçevesi (yuvarlatılmış)
    DrawRectangleRounded(button.rect, 0.25f, 6, bg);
    DrawRectangleRoundedLines(button.rect, 0.25f, 6, (Color){ 0, 0, 0, 80 });
    
    // Metni ortaya yerleştir
    int textWidth = MeasureText(button.label, 18);
    DrawText(button.label,
        (int)(button.rect.x + button.rect.width * 0.5f - textWidth * 0.5f),
        (int)(button.rect.y + 8), 18, fg);
}
```
- **Amacı**: UI butonlarını çizmek
- **Parametreler**:
  - `button`: Buton yapısı (pozisyon, label)
  - `bg`: Arka plan rengi
  - `fg`: Metin rengi

---

### Ses Yönetimi

#### 17. `LoadMusicWithFallback(const char* primaryPath, const char* fallbackPath)`
```c
Music LoadMusicWithFallback(const char* primaryPath, const char* fallbackPath) {
    Music music = { 0 };
    
    // Önce birincil dosyayı dene
    if (FileExists(primaryPath)) {
        music = LoadMusicStream(primaryPath);
    }
    
    // Başarısız olursa alternatif dosyayı dene
    if (music.ctxData == NULL && fallbackPath != NULL && FileExists(fallbackPath)) {
        music = LoadMusicStream(fallbackPath);
    }
    
    return music;
}
```
- **Amacı**: Müziği yüklemeye çalış, dosya yoksa alternatif kullan
- **Kullanım**: `LoadMusicWithFallback("music1.mp3", "music2.ogg")`

#### 18. `ApplyAudioState(SaveData* saveData, Music* music, Sound* coinSound, ...)`
```c
void ApplyAudioState(SaveData* saveData, Music* music, 
                     Sound* coinSound, Sound* rampSound, Sound* crashSound) {
    // Müzik ses seviyesi (kapalıysa 0, açıksa 0.35)
    float musicVolume = saveData->soundEnabled ? 0.35f : 0.0f;
    float soundVolume = saveData->soundEnabled ? 1.0f : 0.0f;

    // Ses seviyelerini ayarla
    SetMusicVolume(*music, musicVolume);
    SetSoundVolume(*coinSound, 0.55f * soundVolume);
    SetSoundVolume(*rampSound, 0.50f * soundVolume);
    SetSoundVolume(*crashSound, 0.45f * soundVolume);

    // Müzik çalmaya başla/durdur
    if (saveData->soundEnabled) PlayMusicStream(*music);
    else PauseMusicStream(*music);
}
```
- **Amacı**: Oyuncunun ses ayarlarına göre sesi konfigüre etmek

---

### Grafik Çizimi

#### 19. `DrawBackground(int screenWidth, int screenHeight, float timeSeconds, float distance)`
```c
void DrawBackground(int screenWidth, int screenHeight, float timeSeconds, float distance) {
    // Gökyüzü degradesi (mavi → sarı)
    DrawRectangleGradientV(0, 0, screenWidth, screenHeight,
        (Color){ 148, 209, 255, 255 },  // Mavi (üst)
        (Color){ 246, 233, 207, 255 }); // Sarı (alt)

    // Güneş
    float sunX = (float)screenWidth - 170.0f;
    float sunY = 110.0f;
    DrawCircle((int)sunX, (int)sunY, 52.0f, (Color){ 255, 233, 120, 255 });  // Ana daire
    DrawCircle((int)sunX + 10, (int)sunY - 10, 72.0f, (Color){ 255, 240, 180, 60 }); // Işık halo'su

    // Bulutlar (5 bulut, soldan sağa hareket ediyor)
    for (int i = 0; i < 5; i++) {
        float drift = fmodf(distance * 0.008f + timeSeconds * 12.0f + i * 230.0f, 
                           (float)screenWidth + 260.0f) - 130.0f;
        float baseY = 85.0f + (i % 2) * 42.0f;  // Üst/alt satırlara değişen yükseklik
        
        // Her bulut 3 elipsten oluşur
        DrawEllipse((int)drift, (int)baseY, 52, 22, (Color){ 255, 255, 255, 180 });
        DrawEllipse((int)drift + 25, (int)baseY - 12, 34, 18, (Color){ 255, 255, 255, 170 });
        DrawEllipse((int)drift - 24, (int)baseY - 8, 30, 16, (Color){ 255, 255, 255, 160 });
    }

    // Dağlar (3 katman, paralaks efekti)
    for (int i = 0; i < 3; i++) {
        float mountainBase = screenHeight - 140.0f + i * 18.0f;
        Color mountain = (Color){ 107 - i * 7, 133 - i * 5, 147 - i * 3, 180 };  // Giderek daha karanlık
        
        for (int m = 0; m < 4; m++) {
            float x = fmodf(distance * (0.03f + i * 0.01f) + m * 420.0f, 
                           (float)screenWidth + 520.0f) - 180.0f;
            Vector2 a = { x, mountainBase };
            Vector2 b = { x + 180.0f, mountainBase - 120.0f - i * 25.0f };
            Vector2 c = { x + 360.0f, mountainBase };
            DrawTriangle(a, b, c, mountain);  // Üçgen dağ
        }
    }
}
```
- **Amacı**: Oyunun arka planını (gökyüzü, güneş, bulutlar, dağlar) çizmek
- **Özellikler**:
  - Bulutlar oyuncunun hareketiyle paralaks efekti yapıyor
  - Dağlar arka planda hareket ediyor
  - Renk desteği yaratıyor (mavi gökyüzü → sarı)

#### 20. `DrawHud(const Car* car, int coins, float bestDistance, ...)`
```c
void DrawHud(const Car* car, int coins, float bestDistance, float goalDistance, 
             float timeRemaining, Texture2D coinTex, Texture2D fuelTex, int screenHeight) {
    // Yakıt çubuğu (sol üst köşe)
    int bx = 20, by = 20, bw = 220, bh = 26;
    DrawRectangleRounded((Rectangle){ bx - 2, by - 2, bw + 4, bh + 4 }, 0.5f, 6, (Color){ 10, 10, 10, 200 });
    DrawRectangleRounded((Rectangle){ bx, by, bw, bh }, 0.5f, 6, (Color){ 50, 50, 50, 255 });
    
    // Yakıt seviyesine göre renk
    Color fuelColor = (car->fuel > 50.0f) ? (Color){ 50, 210, 50, 255 }  // Yeşil
                    : (car->fuel > 25.0f) ? (Color){ 230, 150, 0, 255 }  // Turuncu
                    :                      (Color){ 210, 40, 40, 255 };   // Kırmızı
    float fuelWidth = ClampFloat((car->fuel / 100.0f) * bw, 0.0f, bw);
    if (fuelWidth > 2.0f) DrawRectangleRounded((Rectangle){ bx, by, fuelWidth, bh }, 0.5f, 6, fuelColor);
    DrawText("FUEL", bx + 8, by + 5, 15, WHITE);

    // İkonlar
    if (fuelTex.id > 0) {
        DrawTexturePro(fuelTex,
            (Rectangle){ 0, 0, (float)fuelTex.width, (float)fuelTex.height },
            (Rectangle){ bx + bw + 6, by - 1, 28, 28 },
            (Vector2){ 0, 0 }, 0.0f, WHITE);
    }
    if (coinTex.id > 0) {
        DrawTexturePro(coinTex,
            (Rectangle){ 0, 0, (float)coinTex.width, (float)coinTex.height },
            (Rectangle){ bx, by + bh + 8, 28, 28 },
            (Vector2){ 0, 0 }, 0.0f, WHITE);
    }

    // İstatistikler
    float hudSpeed = fabsf((car->bckw.vel.x + car->frntw.vel.x) * 0.5f) * 2.2f;
    float hudDistance = fmaxf(0.0f, car->pos.x - car->startpos.x);
    int totalSeconds = (int)fmaxf(0.0f, floorf(timeRemaining));
    int minutes = totalSeconds / 60;
    int seconds = totalSeconds % 60;

    DrawText(TextFormat("x %d", coins), bx + 34, by + bh + 14, 20, GOLD);
    DrawText(TextFormat("SPD %.0f", hudSpeed), bx, by + 72, 20, (Color){ 30, 40, 55, 255 });
    DrawText(TextFormat("DIST %.0f m", hudDistance), bx + 100, by + 72, 20, (Color){ 30, 40, 55, 255 });
    DrawText(TextFormat("BEST %.0f m", bestDistance), bx + 100, by + 100, 20, (Color){ 30, 40, 55, 255 });
    DrawText(TextFormat("GOAL %.0f m", goalDistance), bx, by + 100, 20, (Color){ 30, 40, 55, 255 });
    DrawText(TextFormat("TIME %02d:%02d", minutes, seconds), bx + 100, by + 128, 20, (Color){ 30, 40, 55, 255 });
    DrawText("ENTER start  P pause  R restart", 20, screenHeight - 30, 18, (Color){ 30, 40, 55, 255 });
}
```
- **Amacı**: Ekranın üst kısmında oyun bilgilerini göstermek
- **Gösterir**:
  - Yakıt çubuğu (renklendirmeli: yeşil > turuncu > kırmızı)
  - Hız (SPD)
  - Mesafe (DIST)
  - En iyi mesafe (BEST)
  - Hedef mesafe (GOAL)
  - Kalan zaman (TIME)
  - Tuş yardımı

#### 21. `DrawGameOverlay(GameState gameState, Vector2 worldCenter, ...)`
```c
void DrawGameOverlay(GameState gameState, Vector2 worldCenter, 
                     const SaveData* saveData, UiButton startButton, 
                     UiButton restartButton, UiButton menuButton, UiButton soundButton) {
    
    if (gameState == STATE_TITLE) {
        // Başlık ekranı
        DrawText("L300 HILL CLIMB", 70, 70, 44, (Color){ 35, 50, 70, 255 });
        DrawText("Press ENTER to start", 72, 140, 24, (Color){ 35, 50, 70, 255 });
        DrawText("Arrow keys drive. P pauses. R restarts.", 72, 176, 20, (Color){ 35, 50, 70, 255 });
        DrawText("Collect fuel, grab coins, survive the hills.", 72, 210, 20, (Color){ 35, 50, 70, 255 });
        DrawText(TextFormat("Best distance: %.0f m", saveData->bestDistance), 72, 250, 22, (Color){ 35, 50, 70, 255 });
        DrawText(TextFormat("Best coins: %d", saveData->bestCoins), 72, 260, 22, (Color){ 35, 50, 70, 255 });
        DrawText("Textures: project assets in workspace", 72, 500, 18, (Color){ 35, 50, 70, 255 });
        DrawText("Audio: raylib/examples/audio/resources", 72, 525, 18, (Color){ 35, 50, 70, 255 });
        DrawButton(startButton, (Color){ 39, 73, 117, 220 }, RAYWHITE);
        DrawButton(soundButton, (Color){ 73, 39, 117, 220 }, RAYWHITE);
        return;
    }

    if (gameState == STATE_PAUSED || gameState == STATE_GAME_OVER || gameState == STATE_WIN) {
        // Duraklatma / Oyun Bitti / Kazandı ekranları
        DrawRectangle((int)worldCenter.x - 430, (int)worldCenter.y - 190, 860, 170, 
                     (Color){ 0, 0, 0, 110 });  // Yarı saydam siyah arka plan
        
        const char* title = (gameState == STATE_PAUSED) ? "PAUSED" : 
                           (gameState == STATE_WIN ? "YOU WIN" : "STALLED");
        const char* subtitle = (gameState == STATE_PAUSED) ? "Press P to continue" : 
                              "Press R to run again";
        Color titleColor = (gameState == STATE_WIN) ? (Color){ 255, 225, 95, 255 } : RAYWHITE;
        
        DrawText(title, (int)worldCenter.x - MeasureText(title, 52) / 2, 
                (int)worldCenter.y - 110, 52, titleColor);
        DrawText(subtitle, (int)worldCenter.x - MeasureText(subtitle, 22) / 2, 
                (int)worldCenter.y - 48, 22, RAYWHITE);
        
        DrawButton(restartButton, (Color){ 39, 73, 117, 220 }, RAYWHITE);
        DrawButton(menuButton, (Color){ 117, 73, 39, 220 }, RAYWHITE);
        DrawButton(soundButton, (Color){ 73, 39, 117, 220 }, RAYWHITE);
    }
}
```
- **Amacı**: Menü, duraklatma ve oyun sonu ekranlarını çizmek
- **3 Durum**:
  1. **STATE_TITLE**: Başlık ekranı (rekorlar, talimatlar)
  2. **STATE_PAUSED**: Duraklatılmış oyun (devam edin)
  3. **STATE_GAME_OVER/WIN**: Oyun bitti/kazandı

---

### Zemin Üretimi ve Fiziği

#### 22. `GenerateTerrain(int numPoints)`
```c
void GenerateTerrain(int numPoints) {
    if (numPoints > MAX_POINTS) numPoints = MAX_POINTS;
    terrainCount = numPoints;
    float spacing = 50.0f;
    
    // Sinüs dalgaları kullanarak zemin yüksekliğini üret
    for (int i = 0; i < terrainCount; i++) {
        float x = i * spacing;
        float y = 420
            + sinf(x * 0.0028f) * 120    // Büyük ana tepeler
            + sinf(x * 0.0095f) * 50     // Orta seviye dalgalar
            + sinf(x * 0.0210f) * 25;    // Küçük detay dalgalar
        terrainPoints[i] = (Vector2){ x, y };
    }

    // Zemini yumuşat (2 geçiş)
    for (int pass = 0; pass < 2; pass++) {
        for (int i = 1; i < terrainCount - 1; i++) {
            float smoothedY = (terrainPoints[i - 1].y + terrainPoints[i].y + terrainPoints[i + 1].y) / 3.0f;
            terrainPoints[i].y = terrainPoints[i].y * 0.60f + smoothedY * 0.40f;
        }
    }
}
```
- **Amacı**: Oyunun zemin haritasını türetmek
- **Yöntem**:
  1. **Sinüs dalgaları**: 3 farklı frekansta sinüs fonksiyonları ekler (büyük tepeler + detaylar)
  2. **Yumuşatma**: Sert kenarları azaltmak için 2 kez yumuşatır

**Matematiksel Açıklama**:
- Frekans 0.0028: Geniş tepeler (~2240 unit araları)
- Frekans 0.0095: Orta seviye (~660 unit araları)
- Frekans 0.0210: Küçük detaylar (~300 unit araları)

#### 23. `GetTerrainY(float x)`
```c
float GetTerrainY(float x) {
    if (x <= terrainPoints[0].x) return terrainPoints[0].y;  // En başta mı?
    
    // Doğru iki nokta arasını bulup linear interpolation yap
    for (int i = 0; i < terrainCount - 1; i++) {
        if (x >= terrainPoints[i].x && x <= terrainPoints[i+1].x) {
            float t = (x - terrainPoints[i].x) / (terrainPoints[i+1].x - terrainPoints[i].x);
            return terrainPoints[i].y + t * (terrainPoints[i+1].y - terrainPoints[i].y);
        }
    }
    
    return 1000.0f;  // Sondan sonra
}
```
- **Amacı**: Herhangi bir X konumunda zemin yüksekliğini bulmak
- **Yöntem**: Linear interpolation (iki nokta arasında düz çizgi)

#### 24. `GetTerrainSlopeAngle(float x)`
```c
float GetTerrainSlopeAngle(float x) {
    if (terrainCount < 2) return 0.0f;

    for (int i = 0; i < terrainCount - 1; i++) {
        if (x >= terrainPoints[i].x && x <= terrainPoints[i + 1].x) {
            float dx = terrainPoints[i + 1].x - terrainPoints[i].x;
            float dy = terrainPoints[i + 1].y - terrainPoints[i].y;
            if (fabsf(dx) < 0.001f) return 0.0f;
            return atan2f(dy, dx) * RAD2DEG;  // Radyan → derece dönüştür
        }
    }

    int last = terrainCount - 2;
    float dx = terrainPoints[last + 1].x - terrainPoints[last].x;
    float dy = terrainPoints[last + 1].y - terrainPoints[last].y;
    if (fabsf(dx) < 0.001f) return 0.0f;
    return atan2f(dy, dx) * RAD2DEG;
}
```
- **Amacı**: Bir noktada zemin eğiminin açısını hesaplamak (derece cinsinden)
- **Formül**: `angle = atan2(rise, run)`
- **Kullanım**: Arabanın tekerleklerinin zemin açısına göre ayarlanması

---

### Engeller (Obstacles)

#### 25. `SpawnObstacles(void)`
```c
void SpawnObstacles(void) {
    obstacleCount = 0;

    // 8 adet kaya oluştur
    for (int i = 0; i < 8 && obstacleCount < MAX_OBSTACLES; i++) {
        float x = 1600.0f + i * 1700.0f + (float)(rand() % 500 - 250);  // Rasgele x
        obstacles[obstacleCount++] = (Obstacle){
            .pos    = { x, GetTerrainY(x) },
            .type   = OBS_ROCK,
            .width  = 42.0f + (float)(rand() % 22),     // 42-64 pixel genişlik
            .height = 34.0f + (float)(rand() % 22),     // 34-56 pixel yükseklik
            .active = true
        };
    }
}
```
- **Amacı**: Oyunun başında kayaları zemin üzerine yerleştirmek
- **Deseni**: İlk kaya 1600'de, sonra 1700 unit aralıkla, ±250 rasgele sapma

#### 26. `DrawObstacles(void)`
```c
void DrawObstacles(void) {
    for (int i = 0; i < obstacleCount; i++) {
        if (!obstacles[i].active) continue;
        Obstacle* o = &obstacles[i];
        float gY = o->pos.y;

        switch (o->type) {
        case OBS_ROCK: {
            // Organik kaya görünümü (3 tabaka)
            float hw = o->width  / 2.0f;
            float hh = o->height;
            
            // 1. Gölge (biraz sağ-alt)
            DrawEllipse((int)o->pos.x + 4, (int)(gY - hh*0.3f) + 4,
                        (int)hw, (int)(hh*0.55f), (Color){30,20,10,100});
            
            // 2. Ana kaya (koyu gri)
            DrawEllipse((int)o->pos.x, (int)(gY - hh*0.45f),
                        (int)hw, (int)(hh*0.6f), (Color){90,85,80,255});
            
            // 3. Üst highlight (açık gri)
            DrawEllipse((int)o->pos.x - (int)(hw*0.2f), (int)(gY - hh*0.65f),
                        (int)(hw*0.55f), (int)(hh*0.25f), (Color){150,145,138,255});
            
            // 4. Kenar çizgisi (sınır)
            DrawEllipseLines((int)o->pos.x, (int)(gY - hh*0.45f),
                             (int)hw, (int)(hh*0.6f), (Color){55,50,45,255});
            break;
        }
        }
    }
}
```
- **Amacı**: Kayaları dünyada görselleştirmek
- **Yapı**:
  1. Gölge (derinlik)
  2. Ana kütve (koyu gri)
  3. Işık highlight (üst yüzey)
  4. Sınır çizgisi (kontrastı artırır)

#### 27. `ApplyObstacles(Car* car)`
```c
bool ApplyObstacles(Car* car) {
    float dt = GetFrameTime();
    bool hitSomething = false;

    for (int i = 0; i < obstacleCount; i++) {
        if (!obstacles[i].active) continue;
        Obstacle* o = &obstacles[i];

        switch (o->type) {
        case OBS_ROCK: {
            // Her iki tekerleğe çarpışma kontrolü
            Wheel* wheels[2] = { &car->bckw, &car->frntw };  // Arka ve ön teker
            for (int w = 0; w < 2; w++) {
                float dx = wheels[w]->pos.x - o->pos.x;
                float dy = wheels[w]->pos.y - (o->pos.y - o->height * 0.45f);
                
                // Elips çarpışma radius'u
                float rx = o->width  / 2.0f + wheels[w]->radius * 0.7f;
                float ry = o->height * 0.6f + wheels[w]->radius * 0.7f;
                
                // Elips çarpışma denklemi: (dx/rx)² + (dy/ry)² < 1
                if ((dx*dx)/(rx*rx) + (dy*dy)/(ry*ry) < 1.0f) {
                    // Çarpışma normal vektörü hesapla
                    float nx = dx / rx;
                    float ny = dy / ry;
                    float len = sqrtf(nx*nx + ny*ny);
                    if (len > 0.001f) { nx /= len; ny /= len; }
                    
                    // Sert çarpışma (hızlı sıçrama)
                    float bounce = 95.0f;
                    wheels[w]->vel.x += nx * bounce * dt;
                    wheels[w]->vel.y += ny * bounce * dt - 35.0f * dt;  // Yukarı itme
                    wheels[w]->vel.x *= 0.55f;  // Hızdan kayıptan (dramatik çevirme)
                    wheels[w]->vel.y *= 0.85f;
                    
                    // Arabanın dönüşüne spin ekle
                    car->angularVel += (w == 0 ? 2.0f : -2.0f) * bounce;
                    hitSomething = true;
                }
            }
            break;
        }
        }
    }

    return hitSomething;
}
```
- **Amacı**: Arabanın kayalarla çarpışmasını simüle etmek
- **Fiziği**:
  1. **Elips çarpışma testi**: Kaya ellips şekli + tekerlek dairesi
  2. **Normal vektörü**: Çarpışma yönünü belirler
  3. **Sıçrama**: 95 unit/s impuls
  4. **Hız kaybı**: 45-15% hız kaybı (dramatik efekt)
  5. **Spin**: Arabanın dönmesine neden olur

---

### DrawTerrain(void)

#### 28. `DrawTerrain(void)`
```c
void DrawTerrain(void) {
    const float bottomY   = 2000.0f;
    const Color dirtDark  = (Color){101, 67, 33, 255};    // Koyu kahverengi
    const Color dirtLight = (Color){139, 90, 43, 255};    // Açık kahverengi
    const Color dirtBase  = (Color){40, 25, 15, 255};     // Çok koyu

    // Arka kütlenin katmanlarını çiz
    for (int y = 1300; y < 5500; y += 500) {
        DrawRectangle(-200000, y, 400000, 500, dirtBase);  // Muazzam düz katmanlar
    }
    
    // Üçgen şerit: zemin çizgisinden dibe kadar
    if (terrainCount > 1) {
        int pts = terrainCount * 2;
        Vector2* strip = (Vector2*)MemAlloc(sizeof(Vector2) * pts);
        
        // Zemin çizgisini çiz (koyu)
        for (int i = 0; i < terrainCount; i++) {
            strip[i * 2 + 0] = terrainPoints[i];
            strip[i * 2 + 1] = (Vector2){ terrainPoints[i].x, bottomY };
        }
        DrawTriangleStrip(strip, pts, dirtDark);

        // Açık bant (zemin altında)
        for (int i = 0; i < terrainCount; i++) {
            strip[i * 2 + 0] = (Vector2){ terrainPoints[i].x, terrainPoints[i].y + 14.0f };
            strip[i * 2 + 1] = (Vector2){ terrainPoints[i].x, bottomY };
        }
        DrawTriangleStrip(strip, pts, dirtLight);

        MemFree(strip);
    }

    // Yüzey çizgileri (3 katman: kalın → orta → ince, yeşil degrade)
    for (int i = 0; i < terrainCount - 1; i++)
        DrawLineEx(terrainPoints[i], terrainPoints[i+1], 13.0f, (Color){34, 85, 34, 255});   // Koyu yeşil
    for (int i = 0; i < terrainCount - 1; i++)
        DrawLineEx(terrainPoints[i], terrainPoints[i+1],  6.0f, (Color){60,140, 40, 255});   // Orta yeşil
    for (int i = 0; i < terrainCount - 1; i++)
        DrawLineEx(terrainPoints[i], terrainPoints[i+1],  2.0f, (Color){130,210, 80, 255}); // Açık yeşil
}
```
- **Amacı**: Zemin görselini çizmek (toprak + çim)
- **3 Katman**:
  1. **Toprak kütlesi** (koyu kahverengi): Zemin altındaki hacim
  2. **Toprak bant** (açık kahverengi): Derinlik efekti
  3. **Çim çizgileri** (yeşil): Yüzey detayı (3 kalınlıkta)

---

## Özet: Hangi Fonksiyon Neler Yapıyor?

| Fonksiyon | Amaç | Türü |
|-----------|------|------|
| `ClampFloat` | Değeri min-max arasında sınırla | Yardımcı |
| `RandomFloatRange` | Rasgele sayı üret | Yardımcı |
| `PointInRect` | Noktanın dikdörtgende olup olmadığını kontrol et | Yardımcı |
| `LoadSaveData` | Dosyadan oyun progresini yükle | Veri I/O |
| `SaveSaveData` | Oyun progresini dosyaya kaydet | Veri I/O |
| `ResetParticles` | Parçacık efektlerini temizle | Parçacık |
| `SpawnDust` | Toz efekti oluştur | Parçacık |
| `UpdateParticles` | Parçacıkları hareket ettir | Parçacık |
| `DrawParticles` | Parçacıkları çiz | Parçacık |
| `SpawnItems` | Koleksiyonları zemin üzerine yerleştir | Koleksiyonlar |
| `SpawnTimedCollectible` | Oyun sırasında dinamik eşya spawn et | Koleksiyonlar |
| `HandleCollectibles` | Arabanın eşya toplamasını kontrol et | Koleksiyonlar |
| `DrawCollectibleAtWorld` | Eşyaları çiz | Koleksiyonlar |
| `ButtonPressed` | Buton tıklamasını tespit et | UI |
| `DrawButton` | UI butonunu çiz | UI |
| `LoadMusicWithFallback` | Müzik yükle (alternatif ile) | Ses |
| `ApplyAudioState` | Ses ayarlarını uygula | Ses |
| `DrawBackground` | Arka planı çiz (gökyüzü, bulutlar, dağlar) | Grafik |
| `DrawHud` | Oyun bilgilerini üst kısımda göster | Grafik |
| `DrawGameOverlay` | Menü/duraklatma ekranlarını çiz | Grafik |
| `GenerateTerrain` | Sinüs dalgalarından zemin oluştur | Zemin |
| `GetTerrainY` | X'te zemin yüksekliğini bulunuz | Zemin |
| `GetTerrainSlopeAngle` | X'te zemin eğiminin açısını al | Zemin |
| `SpawnObstacles` | Kayaları yerleştir | Engeller |
| `DrawObstacles` | Kayaları çiz | Engeller |
| `ApplyObstacles` | Kayalarla çarpışma kontrol et | Engeller |
| `DrawTerrain` | Zemin toprak ve çimi çiz | Zemin |

---

## Oyunun Ana Akışı

1. **Başlangıç**: `GenerateTerrain()` → zemin noktaları üretilir
2. **Oyun Başlıyor**: `SpawnItems()` ve `SpawnObstacles()` → eşyalar ve engeller yerleştirilir
3. **Her Frame**:
   - `UpdateParticles()` → parçacıklar hareket eder
   - `ApplyObstacles()` → kaya çarpışmaları kontrol edilir
   - `HandleCollectibles()` → eşya toplanması kontrol edilir
   - `SpawnTimedCollectible()` → yeni eşya yaratılabilir
4. **Çizim**:
   - `DrawBackground()` → arka plan
   - `DrawTerrain()` → zemin
   - `DrawObstacles()` → engeller
   - `DrawCollectibleAtWorld()` → eşyalar
   - `DrawParticles()` → parçacık efektleri
   - `DrawHud()` → oyun bilgileri
   - `DrawGameOverlay()` → menü/duraklatma
5. **Veri**: `SaveSaveData()` → oyun bittiğinde progres kaydedilir

---

## Teknik Detaylar

### Kullanılan Raylib Fonksiyonları
- `DrawRectangleGradientV()`: Degrade arka plan
- `DrawCircle()`, `DrawCircleV()`, `DrawCircleLines()`: Daire çizimi
- `DrawEllipse()`, `DrawEllipseLines()`: Elips çizimi
- `DrawTriangle()`, `DrawTriangleStrip()`: Üçgen çizimi
- `DrawLineEx()`: Çizgi çizimi
- `DrawTexturePro()`: Doku çizimi (ölçeklenmiş)
- `CheckCollisionCircles()`: Çember çarpışma testi
- `PlaySound()`, `PlayMusicStream()`: Ses oynatma
- `GetFrameTime()`: Frame zamanı (dt)
- `IsMouseButtonPressed()`: Fare tıklaması
- `GetMousePosition()`: Fare konumu

### Fizik Sabitler
- **Gravity**: 500 units/s² (aşağı çekme)
- **Friction**: 0.8 (hava direnci)
- **Rock Bounce**: 95 units/s (çarpışma kuvveti)
- **Height Loss**: 55% hız kaybı (dramatik çevirme)

