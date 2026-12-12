# Vie de Chat - Game Boy Color
#   make        compile viedechat.gbc (télécharge GBDK-2020 au premier lancement)
#   make gfx    régénère gfx.c et gfx.h : make gfx FONT=/chemin/vers/police.ttf
#   make clean  supprime les fichiers produits par la compilation
ROM := viedechat.gbc

.PHONY: all gfx clean

all: $(ROM)

$(ROM): main.c gfx.c gfx.h build.sh
	./build.sh

gfx:
	@test -n "$(FONT)" || { echo "Usage : make gfx FONT=/chemin/vers/police.ttf" >&2; exit 1; }
	python3 gen.py "$(FONT)" .

clean:
	rm -f $(ROM) viedechat.map viedechat.noi viedechat.ihx viedechat.sym prev_room.png prev_sprites.png
