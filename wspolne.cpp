#include "wspolne.h"

#include <iostream>
#include <cstdio>
#include <cstdlib>
#include <unistd.h>
#include <fcntl.h>

void blad(const char* nazwa)
{
    perror(nazwa);
    exit(1);
}

void loguj(std::string rola, std::string wiadomosc)
{
    std::string linia = "[" + rola + " PID=" + std::to_string(getpid()) + "] " + wiadomosc + "\n";

    std::cout << linia;

    int plik = open("raport.txt", O_WRONLY | O_CREAT | O_APPEND, 0600);
    if (plik == -1)
    {
        blad("open raport.txt");
    }

    if (write(plik, linia.c_str(), linia.size()) == -1)
    {
        blad("write raport.txt");
    }

    if (close(plik) == -1)
    {
        blad("close raport.txt");
    }
}