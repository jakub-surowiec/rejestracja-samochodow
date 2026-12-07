all:
	g++ dyrektor.cpp wspolne.cpp -o dyrektor
	g++ biletomat.cpp wspolne.cpp -o biletomat
	g++ urzednik.cpp wspolne.cpp -o urzednik
	g++ kasa.cpp wspolne.cpp -o kasa
	g++ petent.cpp wspolne.cpp -o petent

clean:
	rm -f dyrektor biletomat urzednik kasa petent raport.txt