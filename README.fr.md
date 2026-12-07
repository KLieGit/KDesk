# KDesk

[English](README.md) · **Français**

Votre PC Windows sur votre iPhone ou iPad, avec des commandes façon AnyDesk.
KDesk est une variante personnelle de [Moonlight iOS](https://github.com/moonlight-stream/moonlight-ios).

## Il faut

- Un iPhone ou un iPad sous **iOS 15** ou plus récent
- Un PC avec [Sunshine](https://github.com/LizardByte/Sunshine)
- [SideStore](https://sidestore.io) sur l'iPhone ou l'iPad
- Un compte GitHub gratuit (pour télécharger l'application)

Pas encore de version Android.

## Installer

1. Installez Sunshine sur le PC et créez son identifiant.
2. Sur cette page, ouvrez **Actions**, puis la dernière exécution réussie de la branche `anydesk`.
3. Téléchargez le fichier **KDesk** en bas de page et décompressez-le : vous obtenez `KDesk.ipa`.
4. Ouvrez `KDesk.ipa` avec SideStore.

## Se connecter

1. Ouvrez KDesk sur le même réseau que le PC.
2. Touchez votre PC. KDesk affiche un code PIN.
3. Saisissez ce code dans Sunshine (`https://localhost:47990`, onglet **PIN**).
4. Touchez **Desktop** ou une application.

## Pendant une session

| Geste | Effet |
|---|---|
| Glisser depuis le bord **droit**, garder le doigt, aller sur une bulle, relâcher | Utiliser le menu |
| Glisser depuis le bord **gauche** | Se déconnecter |
| Toucher avec trois doigts | Ouvrir ou fermer le clavier |

Le menu contient :

- **Moniteur distant** : écran 1, 2 ou 3 du PC
- **Clavier et manette** : clavier, manette à l'écran
- **Actions** : gestionnaire des tâches, Alt+Tab, menu Démarrer, explorateur de fichiers, bureau, verrouillage, fermer la fenêtre
- **Paramètres de session** : statistiques
- **Fermer la session**

## Compiler

Chaque envoi de code fabrique un IPA non signé avec [GitHub Actions](.github/workflows/ci.yml). Pas besoin de Mac.

## Licence

[GPLv3](LICENSE.txt), comme Moonlight. Tout le travail de streaming vient de [Moonlight](https://github.com/moonlight-stream).
KDesk n'est affilié ni à Moonlight ni à AnyDesk.
