# KDesk sous Linux

Un seul fichier, `KDesk-<version>-x86_64.AppImage`. Il n'y a rien à installer : on le rend
exécutable et on le lance. Le PC à contrôler doit avoir Sunshine.

## 1. Lancer

```sh
cd ~/Téléchargements        # ou ~/Downloads
chmod +x KDesk-*.AppImage
./KDesk-*.AppImage
```

À la souris : clic droit sur le fichier, **Propriétés**, cocher **Exécutable**, puis double clic.

**Rien ne se passe, ou un message parle de FUSE ?** Il manque un petit composant. Au choix :

| Distribution | Commande |
|---|---|
| Ubuntu, Debian, Mint, Pop!_OS, Zorin | `sudo apt install fuse3` |
| Fedora, Nobara, Bazzite | `sudo dnf install fuse3` (Bazzite : déjà présent) |
| Arch, Manjaro, EndeavourOS, SteamOS | `sudo pacman -S fuse3` (SteamOS : déjà présent) |
| openSUSE | `sudo zypper install fuse3` |

Ou sans rien installer, sur n'importe laquelle :

```sh
./KDesk-*.AppImage --appimage-extract-and-run
```

## 2. L'ajouter au menu des applications

À copier d'un bloc, depuis le dossier du fichier :

```sh
mkdir -p ~/.local/bin ~/.local/share/applications ~/.local/share/icons
cp KDesk-*.AppImage ~/.local/bin/KDesk.AppImage
chmod +x ~/.local/bin/KDesk.AppImage
(cd /tmp && ~/.local/bin/KDesk.AppImage --appimage-extract 'usr/share/icons/*' >/dev/null &&
  cp "$(find squashfs-root -name moonlight.svg | head -1)" ~/.local/share/icons/kdesk.svg && rm -r squashfs-root)
cat > ~/.local/share/applications/kdesk.desktop <<FIN
[Desktop Entry]
Type=Application
Name=KDesk
Comment=Contrôler un autre PC
Exec=$HOME/.local/bin/KDesk.AppImage
Icon=$HOME/.local/share/icons/kdesk.svg
Categories=Network;RemoteAccess;
FIN
```

**Mettre à jour** : refaire ce bloc avec le nouveau fichier. Les PC associés sont gardés.

**Désinstaller** :

```sh
rm ~/.local/bin/KDesk.AppImage ~/.local/share/applications/kdesk.desktop ~/.local/share/icons/kdesk.svg
```

## 3. Avoir une image fluide

Sans le pilote vidéo, KDesk marche mais fait travailler le processeur.

| Carte graphique | Ubuntu, Debian, Mint | Fedora | Arch, Manjaro | openSUSE |
|---|---|---|---|---|
| Intel | `sudo apt install intel-media-va-driver` | `sudo dnf install intel-media-driver` (dépôt RPM Fusion) | `sudo pacman -S intel-media-driver` | `sudo zypper install intel-media-driver` |
| AMD | `sudo apt install mesa-va-drivers` | `sudo dnf install mesa-va-drivers-freeworld` (dépôt RPM Fusion) | `sudo pacman -S mesa` | pilotes Mesa du dépôt Packman |
| NVIDIA | pilote propriétaire, par l'outil « Pilotes additionnels » | pilote du dépôt RPM Fusion | `sudo pacman -S nvidia-utils` | pilote du dépôt NVIDIA |

## 4. S'en servir

- Cliquer sur un PC affiche directement son écran.
- Un petit trait en haut de l'image ouvre la barre : écrans 1, 2, 3, coller, plein écran, épingler, fermer.
- `Ctrl+Alt+Maj+Q` ferme la session, `Ctrl+Alt+Maj+X` entre dans le plein écran ou en sort,
  `Ctrl+Alt+Maj+Z` libère la souris et le clavier.

**Alt+Tab ou la touche Super agissent sur ton Linux et non sur l'autre PC ?** C'est le bureau
qui garde ces touches. Avec GNOME sous Wayland, les autoriser puis relancer KDesk :

```sh
gsettings set org.gnome.mutter.wayland xwayland-allow-grabs true
gsettings set org.gnome.mutter.wayland xwayland-grab-access-rules "['com.moonlight_stream.Moonlight']"
```

Sinon, choisir la session « X11 » ou « Xorg » à l'écran de connexion, si elle est proposée.

**Le PC n'apparaît pas tout seul ?** Taper son adresse dans la barre du haut.

## 5. Là où ça ne marchera pas tel quel

- Systèmes d'avant 2022 (Ubuntu 20.04, Debian 11) : trop anciens, message `GLIBC_2.35 not found`.
- Alpine et autres systèmes sans glibc ; NixOS demande `appimage-run KDesk-*.AppImage`.
- Processeurs ARM (Raspberry Pi) : le fichier est pour les PC 64 bits classiques.
