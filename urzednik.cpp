#include "wspolne.h"
#include <unistd.h>
#include <string>

int main(int argc, char* argv[])
{
    std::string kategoria = "BRAK";
    if (argc > 1)
    {
        kategoria = argv[1];
    }

    loguj("URZEDNIK " + kategoria, "Zaczynam zmiane");
    sleep(1);
    loguj("URZEDNIK " + kategoria, "Koncze zmiane");
    return 0;
}