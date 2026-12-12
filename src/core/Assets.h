#pragma once
#include <string>

// Szuka pliku zasobu (np. "resources/textures/floor.jpg") w katalogu roboczym,
// katalogach nadrzędnych oraz obok pliku .exe. Dzięki temu program działa
// niezależnie od tego, czy uruchomiono go z build/Release, out/build/x64-Debug itp.
// Zwraca pustą ścieżkę, jeśli pliku nie znaleziono.
std::string findAsset(const std::string& relativePath);

// Ładuje teksturę z mipmapami (i filtrowaniem anizotropowym, jeśli dostępne).
//  gain    - mnożnik jasności tekseli (np. 2.0 dla bardzo ciemnej tekstury ściany)
//  maxSize - większe obrazy są zmniejszane (szybsze ładowanie, mniej pamięci)
// Zwraca 0, jeśli nie udało się wczytać pliku.
unsigned int loadTexture(const std::string& relativePath, float gain = 1.0f, int maxSize = 2048);
