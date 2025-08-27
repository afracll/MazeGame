#include "harita.hpp"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <windows.h> // Bu satırı ekle

// --------- Globaller ---------
int yukseklik, genislik;
char **harita;
bool **ziyaretEdildi;

Konum baslangic{ -1,-1 };
Konum oyuncu{ -1,-1 };   // anlık konum (animasyonda güncellenir)
Konum cikis{ -1,-1 };

StackNode *hareketStack = nullptr;
int stackTop = -1;
int stackCapacity = 0;

// YonChr: 0=asagi(v), 1=sol(<), 2=yukari(^), 3=sag(>)
static const char YonChr[4] = {'v','<','^','>'};

// --------- Yardımcı ---------
static inline void sleep_ms(int ms){
    Sleep(ms); // std::this_thread::sleep_for yerine Sleep kullanıyoruz
}

static inline bool yurunebilir(char ch){
    // duvar haricindeki her sey yürünebilir: ' ', 'S', 'E'
    return ch != '#';
}

// --------- Harita ---------
void haritaOku(const char *dosyaAdi)
{
    FILE *fp = fopen(dosyaAdi, "r");
    if (!fp) { perror("Harita dosyasi acilamadi"); exit(EXIT_FAILURE); }

    char satir[1024];
    yukseklik = 0; genislik = 0;

    while (fgets(satir, sizeof(satir), fp))
    {
        int uzunluk = (int)strlen(satir);
        if (uzunluk>0 && satir[uzunluk-1]=='\n') { satir[--uzunluk]='\0'; }
        if (uzunluk > genislik) genislik = uzunluk;
        yukseklik++;
    }

    harita = (char**)malloc(yukseklik * sizeof(char*));
    ziyaretEdildi = (bool**)malloc(yukseklik * sizeof(bool*));
    if (!harita || !ziyaretEdildi) { perror("malloc"); exit(EXIT_FAILURE); }

    rewind(fp);

    for (int i=0;i<yukseklik;i++)
    {
        harita[i] = (char*)malloc(genislik * sizeof(char));
        ziyaretEdildi[i] = (bool*)malloc(genislik * sizeof(bool));
        if (!harita[i] || !ziyaretEdildi[i]) { perror("malloc"); exit(EXIT_FAILURE); }

        if (fgets(satir, sizeof(satir), fp))
        {
            int len = (int)strlen(satir);
            if (len>0 && satir[len-1]=='\n') { satir[--len]='\0'; }
            for (int j=0;j<genislik;j++){
                harita[i][j] = (j<len) ? satir[j] : '#'; // eksikleri duvarla doldur
                ziyaretEdildi[i][j] = false;
            }
        } else {
            for (int j=0;j<genislik;j++){
                harita[i][j] = '#';
                ziyaretEdildi[i][j] = false;
            }
        }
    }
    fclose(fp);
}

void temizleEkran() {
    // VS Code terminalinde çalışan ANSI temizleme
    std::cout << "\x1b[2J\x1b[H";
}

void haritaYazdir()
{
    temizleEkran();
    for (int i=0;i<yukseklik;i++){
        for (int j=0;j<genislik;j++){
            if (i==baslangic.x && j==baslangic.y)                 std::cout << 'S';
            else if (i==cikis.x && j==cikis.y)                    std::cout << 'E';
            else if (i==oyuncu.x && j==oyuncu.y)                  std::cout << '@';
            else if (ziyaretEdildi[i][j] && harita[i][j]==' ')    std::cout << '.';
            else                                                  std::cout << harita[i][j];
        }
        std::cout << '\n';
    }
}

// kenarda ' ', 'S', 'E' kabul edilir — 'S': giriş, 'E': çıkış
void girisCikisBul(int *gx, int *gy, int *cx, int *cy)
{
    *gx=*gy=*cx=*cy=-1;

    auto kenar = [&](int i,int j){ return i==0 || j==0 || i==yukseklik-1 || j==genislik-1; };

    for (int i=0;i<yukseklik;i++){
        for (int j=0;j<genislik;j++){
            if (!kenar(i,j)) continue;
            char ch = harita[i][j];
            bool uygun = (ch==' ' || ch=='S' || ch=='E');
            if (!uygun) continue;

            if (ch=='S')            { *gx=i; *gy=j; }
            else if (ch=='E')       { *cx=i; *cy=j; }
            else if (*gx==-1)       { *gx=i; *gy=j; }
            else if (*cx==-1)       { *cx=i; *cy=j; }
        }
    }
    if (*gx==-1 || *cx==-1) {
        std::cout << "Labirentte giris veya cikis bulunamadi!\n";
        exit(EXIT_FAILURE);
    }
}

// --------- Stack ---------
void stackInit(){
    stackCapacity = yukseklik * genislik;
    hareketStack = (StackNode*)malloc(stackCapacity * sizeof(StackNode));
    stackTop = -1;
}
void push(int x,int y,int yon){
    if (stackTop+1 >= stackCapacity) { std::cout<<"Stack tasma!\n"; return; }
    hareketStack[++stackTop] = {x,y,yon};
}
StackNode pop(){
    if (stackTop < 0) { std::cout<<"Stack bos!\n"; exit(EXIT_FAILURE); }
    return hareketStack[stackTop--];
}
bool stackEmpty(){ return stackTop < 0; }

// ÇÖZÜM VARSA, stack içinden yolu oklarla çiz (S ve E’yi bozma)
static void yoluOklarlaCiz()
{
    if (stackTop <= 0) return; // sadece giriş varsa çizecek bir şey yok
    for (int k = 1; k <= stackTop; ++k) {
        const StackNode& prev = hareketStack[k-1];
        const StackNode& curr = hareketStack[k];
        // prev hücresine, curr'e gidiş yönünün tersini belirten ok bas
int tersYon = (curr.yon + 2) % 4; // Yönlerin tersini bul (0<->2, 1<->3)
if ((prev.x!=baslangic.x || prev.y!=baslangic.y) && harita[prev.x][prev.y]==' ')
    harita[prev.x][prev.y] = YonChr[tersYon];
    }
}

// --------- OTOMATİK ÇÖZÜCÜ (DFS / backtracking + animasyon) ---------
bool otomatikCozAdimli(int delay_ms)
{
    const int dx[4] = {+1, 0, -1, 0}; // 0=asagi,1=sol,2=yukari,3=sag
    const int dy[4] = { 0,-1,  0,+1};

    stackInit();
    for (int i=0;i<yukseklik;i++)
        for (int j=0;j<genislik;j++)
            ziyaretEdildi[i][j] = false;

    // BAŞLANGIÇ
    oyuncu = baslangic;
    ziyaretEdildi[oyuncu.x][oyuncu.y] = true;
    push(oyuncu.x, oyuncu.y, -1); // Hata yakalama için: doğru satır altta

    haritaYazdir();
    sleep_ms(delay_ms);

    bool bulundu = false;

    while (!stackEmpty())
    {
        // tepe eleman (bak)
        StackNode cur = hareketStack[stackTop];
        oyuncu = {cur.x, cur.y};      // anlık konumu güncelle
        haritaYazdir();
        sleep_ms(delay_ms);

        if (cur.x==cikis.x && cur.y==cikis.y) { bulundu=true; break; }

        bool ilerledik = false;
        for (int dir=0; dir<4; ++dir){
            int nx = cur.x + dx[dir];
            int ny = cur.y + dy[dir];

            if (nx<0 || ny<0 || nx>=yukseklik || ny>=genislik) continue;
            if (!yurunebilir(harita[nx][ny])) continue;
            if (ziyaretEdildi[nx][ny]) continue;

            // ileri
            ziyaretEdildi[nx][ny] = true;
            push(nx, ny, dir);

            // animasyon: yeni konuma “yuruduk”
            oyuncu = {nx, ny};
            haritaYazdir();
            sleep_ms(delay_ms);

            ilerledik = true;
            break;
        }

        if (!ilerledik){
            // çıkmaz: geri dön (pop et), yeni tepe mevcut ebeveyn olur
            (void)pop();
            if (!stackEmpty()){
                oyuncu = {hareketStack[stackTop].x, hareketStack[stackTop].y};
                haritaYazdir();
                sleep_ms(delay_ms);
            }
        }
    }

    if (bulundu){
        // son bir kez çıkışı göster
        oyuncu = cikis;
        haritaYazdir();
        sleep_ms(delay_ms);

        // yolu oklarla çiz ve nihai haritayı bas
        yoluOklarlaCiz();
        haritaYazdir();
        return true;
    }
    return false;
}
