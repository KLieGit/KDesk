# KDesk

[English](README.md) · **Français**

Votre PC Windows sur votre téléphone, votre tablette ou un autre PC, avec des commandes façon AnyDesk.
KDesk est une variante personnelle de Moonlight ([iOS](https://github.com/moonlight-stream/moonlight-ios), [Android](https://github.com/moonlight-stream/moonlight-android), [PC](https://github.com/moonlight-stream/moonlight-qt)).

## Il faut

- Un PC avec [Sunshine](https://github.com/LizardByte/Sunshine)
- **iPhone ou iPad** : iOS 15 ou plus récent et [SideStore](https://sidestore.io)
- **Android** : 5.0 ou plus récent (la version Android est neuve et peu essayée)
- **Windows** : 10 ou 11, 64 bits

## Installer

D'abord, installez Sunshine sur le PC à contrôler et créez son identifiant.
Ensuite, tout se télécharge sur la page [**Releases**](../../releases).

### Android

1. Téléchargez `KDesk.apk` (« KDesk Android »).
2. Ouvrez-le sur le téléphone et autorisez l'installation.

### iPhone et iPad

1. Téléchargez `KDesk.ipa` (« KDesk iPhone »).
2. Ouvrez-le avec SideStore.

### Windows

1. Téléchargez `KDesk-PC-Setup-….exe` (« KDesk Windows ») et lancez-le.
2. Si Windows affiche « Windows a protégé votre ordinateur » : **Informations complémentaires**, puis **Exécuter quand même** (le programme n'est pas signé).

## Se connecter

1. Ouvrez KDesk sur le même réseau que le PC.
2. Touchez votre PC. KDesk affiche un code PIN.
3. Saisissez ce code dans Sunshine (`https://localhost:47990`, onglet **PIN**).
4. Sur un ordinateur, c'est fini : cliquer sur le PC affiche son écran. Sur téléphone, touchez **Desktop** ou une application. Toucher ce qui tourne déjà reprend la session ; un appui long permet de quitter.

## Pendant une session, sur ordinateur

Un petit trait en haut de l'image ouvre la barre : écrans 1, 2 et 3, coller, plein écran, garder la barre ouverte, fermer.
Alt+Tab et la touche Windows agissent sur le PC contrôlé. `Ctrl+Alt+Maj+Z` rend la souris et le clavier à votre ordinateur.

## Pendant une session, sur téléphone

| Geste | Effet |
|---|---|
| Glisser depuis le bord **gauche ou droit**, garder le doigt, aller sur une bulle, relâcher | Utiliser le menu |
| Choisir la dernière bulle, **Fermer la session** | Se déconnecter |
| Pincer | Zoomer |
| Toucher avec trois doigts | Clic du milieu |
| Toucher, reposer le doigt et glisser (mode pavé tactile) | Déplacer une fenêtre |

Le téléphone peut être tenu droit ou couché.
Si vous changez d'application, vous revenez sur le même écran du PC (iOS garde la session ouverte environ 30 secondes puis la relance ; Android se reconnecte).

Le menu contient :

- **Moniteur distant** : écran 1, 2 ou 3 du PC
- **Clavier et manette** : clavier, manette à l'écran, coller sur le PC le texte du téléphone
- **Souris libre (pour les jeux)** : sur le Bureau, sinon le pointeur reste sur l'écran affiché
- **Actions** : gestionnaire des tâches, Alt+Tab, menu Démarrer, explorateur de fichiers, bureau, verrouillage, fermer la fenêtre
- **Paramètres de session** : statistiques
- **Fermer la session**

## Compiler

GitHub Actions fabrique toutes les applications, sans Mac : [iOS](.github/workflows/ci.yml) (IPA non signé), [Android](.github/workflows/android.yml) (APK, code dans [`android/`](android)) et [Windows](.github/workflows/windows.yml) (code dans [`pc/`](pc/KDESK.md)).

## Licence

[GPLv3](LICENSE.txt), comme Moonlight. Tout le travail de streaming vient de [Moonlight](https://github.com/moonlight-stream).
KDesk n'est affilié ni à Moonlight ni à AnyDesk.
