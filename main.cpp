#include <iostream>
#include <cstdlib>   // system
#include "harita.hpp"

int main() {
#ifdef _WIN32
    system("chcp 65001 > nul");
#endif
    std::cout << "=== OTOMATIK LABIRENT COZUCU (DFS, ADIMLI) ===\n";

    haritaOku("harita.txt"); // dosya adi: harita.txt

    int gx,gy,cx,cy;
    girisCikisBul(&gx,&gy,&cx,&cy);
    baslangic = {gx,gy};
    oyuncu    = baslangic;
    cikis     = {cx,cy};

    bool ok = otomatikCozAdimli(120); // animasyon hızı (ms)

    if (ok) std::cout << "\nCozum bulundu, yol oklarla isaretlendi.\n";
    else    std::cout << "\nCozum bulunamadi :(\n";

    for (int i=0;i<yukseklik;i++){ free(harita[i]); free(ziyaretEdildi[i]); }
    free(harita); free(ziyaretEdildi); free(hareketStack);
    return 0;
}
