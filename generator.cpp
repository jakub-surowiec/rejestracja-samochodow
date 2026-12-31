#include "wspolne.h"

#include <vector>

int main()
{
    loguj("GENERATOR", "Startuje generowanie petentow");

    std::vector<pid_t> pidy_petentow;

    for (int i = 0; i < 100; i++)
    {
        pidy_petentow.push_back(uruchom_proces("./petent", NULL));
    }

    for (pid_t pid : pidy_petentow)
    {
        czekaj_na_proces(pid);
    }

    loguj("GENERATOR", "Wszyscy petenci zakonczyli prace");
    return 0;
}