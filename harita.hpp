#pragma once
#include <iostream>
#include <cstdlib>
#include <cstring>

// --- Veri yapıları ---
struct Konum { int x, y; };

struct StackNode {
    int x, y;
    int yon; // 0=asagi, 1=sol, 2=yukari, 3=sag (BURAYA GELME yönü)
};

// --- Globaller ---
extern int yukseklik, genislik;
extern char **harita;
extern bool **ziyaretEdildi;

extern Konum baslangic; // giriş
extern Konum oyuncu;    // anlık konum (animasyon)
extern Konum cikis;     // çıkış

// --- Stack ---
extern StackNode *hareketStack;
extern int stackTop;
extern int stackCapacity;

// --- Harita & Yazdırma ---
void haritaOku(const char *dosyaAdi);
void haritaYazdir();                 // '@' = anlık, 'S' = giriş, 'E' = çıkış, '.' = ziyaret
void girisCikisBul(int *gx, int *gy, int *cx, int *cy);
void temizleEkran();

// --- Stack işlemleri ---
void stackInit();
void push(int x, int y, int yon);
StackNode pop();
bool stackEmpty();

// --- ÇÖZÜCÜ (OTOMATİK + ANİMASYON) ---
bool otomatikCozAdimli(int delay_ms); // true → çıkış bulundu
