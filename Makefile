all:
	g++ -Wall -o dyrektor dyrektor.cpp wspolne.cpp
	g++ -Wall -o generator generator.cpp wspolne.cpp
	g++ -Wall -o biletomat biletomat.cpp wspolne.cpp
	g++ -Wall -o petent petent.cpp wspolne.cpp
	g++ -Wall -o kasa kasa.cpp wspolne.cpp
	g++ -Wall -o urzednik urzednik.cpp wspolne.cpp

clean:
	rm -f dyrektor generator biletomat petent kasa urzednik raport.txt