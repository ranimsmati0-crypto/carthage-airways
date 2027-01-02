CC = gcc
CFLAGS = -Wall -g `pkg-config --cflags gtk+-2.0` -Isrc/vols -Iui/src -DPACKAGE_DATA_DIR=\"data\" -DPACKAGE_SOURCE_DIR=\".\" -DPACKAGE=\"vols\"
LIBS = `pkg-config --libs gtk+-2.0`

vols: ui/src/main.o ui/src/interface.o ui/src/callbacks.o ui/src/support.o ui/src/vols_ui.o src/vols/vols.o src/vols/avions.o ui/src/affectation.o src/vols/annulation.o ui/src/statistiques.o
	$(CC) ui/src/main.o ui/src/interface.o ui/src/callbacks.o ui/src/support.o ui/src/vols_ui.o src/vols/vols.o src/vols/avions.o ui/src/affectation.o src/vols/annulation.o ui/src/statistiques.o -o vols -g $(LIBS)

ui/src/main.o: ui/src/main.c ui/src/interface.h ui/src/support.h ui/src/vols_ui.h
	$(CC) $(CFLAGS) -c ui/src/main.c -o ui/src/main.o -g

ui/src/interface.o: ui/src/interface.c ui/src/callbacks.h ui/src/interface.h ui/src/support.h
	$(CC) $(CFLAGS) -c ui/src/interface.c -o ui/src/interface.o -g

ui/src/callbacks.o: ui/src/callbacks.c ui/src/callbacks.h ui/src/interface.h ui/src/support.h ui/src/vols_ui.h src/vols/vols.h
	$(CC) $(CFLAGS) -c ui/src/callbacks.c -o ui/src/callbacks.o -g

ui/src/support.o: ui/src/support.c ui/src/support.h
	$(CC) $(CFLAGS) -c ui/src/support.c -o ui/src/support.o -g

ui/src/vols_ui.o: ui/src/vols_ui.c ui/src/vols_ui.h src/vols/vols.h
	$(CC) $(CFLAGS) -c ui/src/vols_ui.c -o ui/src/vols_ui.o -g

src/vols/vols.o: src/vols/vols.c src/vols/vols.h
	$(CC) $(CFLAGS) -c src/vols/vols.c -o src/vols/vols.o -g

test_vols: src/vols/test_vols.c src/vols/vols.c src/vols/vols.h
	$(CC) -Wall -g -Isrc/vols src/vols/test_vols.c src/vols/vols.c -o test_vols

demo_design: src/common/demo_design.c src/common/design.c src/common/design.h
	$(CC) $(CFLAGS) -Isrc/common src/common/demo_design.c src/common/design.c -o demo_design $(LIBS)

clean:
	rm -f ui/src/main.o ui/src/interface.o ui/src/callbacks.o ui/src/support.o ui/src/vols_ui.o src/vols/vols.o vols test_vols demo_design test_saisie auth ui/auth/src/main.o ui/auth/src/interface.o ui/auth/src/callbacks.o ui/auth/src/support.o


test_saisie: src/vols/test_saisie.c
	$(CC) -Wall -g src/vols/test_saisie.c -o test_saisie

auth: ui/auth/src/main.o ui/auth/src/interface.o ui/auth/src/callbacks.o ui/auth/src/support.o src/common/utilisateurs.o
	$(CC) ui/auth/src/main.o ui/auth/src/interface.o ui/auth/src/callbacks.o ui/auth/src/support.o src/common/utilisateurs.o -o auth -g $(LIBS)

ui/auth/src/main.o: ui/auth/src/main.c ui/auth/src/interface.h ui/auth/src/support.h
	$(CC) $(CFLAGS) -c ui/auth/src/main.c -o ui/auth/src/main.o -g

ui/auth/src/interface.o: ui/auth/src/interface.c ui/auth/src/callbacks.h ui/auth/src/interface.h ui/auth/src/support.h
	$(CC) $(CFLAGS) -c ui/auth/src/interface.c -o ui/auth/src/interface.o -g

ui/auth/src/callbacks.o: ui/auth/src/callbacks.c ui/auth/src/callbacks.h ui/auth/src/interface.h ui/auth/src/support.h
	$(CC) $(CFLAGS) -Isrc/common -c ui/auth/src/callbacks.c -o ui/auth/src/callbacks.o -g

ui/auth/src/support.o: ui/auth/src/support.c ui/auth/src/support.h
	$(CC) $(CFLAGS) -c ui/auth/src/support.c -o ui/auth/src/support.o -g

src/common/utilisateurs.o: src/common/utilisateurs.c src/common/utilisateurs.h
	$(CC) $(CFLAGS) -c src/common/utilisateurs.c -o src/common/utilisateurs.o -g

src/vols/avions.o: src/vols/avions.c src/vols/avions.h src/vols/vols.h
	$(CC) $(CFLAGS) -c src/vols/avions.c -o src/vols/avions.o -g

ui/src/affectation.o: ui/src/affectation.c ui/src/affectation.h src/vols/avions.h src/vols/vols.h
	$(CC) $(CFLAGS) -c ui/src/affectation.c -o ui/src/affectation.o -g

src/vols/annulation.o: src/vols/annulation.c src/vols/annulation.h src/vols/vols.h
	$(CC) $(CFLAGS) -c src/vols/annulation.c -o src/vols/annulation.o -g

ui/src/statistiques.o: ui/src/statistiques.c ui/src/statistiques.h src/vols/vols.h src/vols/annulation.h
	$(CC) $(CFLAGS) -c ui/src/statistiques.c -o ui/src/statistiques.o -g
