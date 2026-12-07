#include "wspolne.h"
#include <unistd.h>

int main()
{
    loguj("PETENT", "Wchodze do urzedu");
    sleep(1);
    loguj("PETENT", "Wychodze z urzedu");
    return 0;
}