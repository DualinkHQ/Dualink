# Dualink

[English](README.md) · [日本語](README.ja.md) · [한국어](README.ko.md) · [简体中文](README.zh-CN.md) · [繁體中文](README.zh-TW.md) · **Français**

[Site web](https://dualink.riyo.me/fr/) · [Builds](https://github.com/DualinkHQ/Dualink/actions) · [Versions](https://github.com/DualinkHQ/Dualink/releases)

Dualink est **gratuit et open source**. Regardez les deux écrans de votre 3DS sur votre PC ou utilisez la console portable comme pavé tactile et manette sans fil. Connectez les deux appareils au même réseau de confiance.

[Téléchargez Dualink](https://dualink.riyo.me/fr/download/) pour Windows x64 et votre 3DS compatible avec les applications homebrew. Choisissez le fichier CIA pour le menu HOME ou le fichier 3DSX pour Homebrew Launcher. Sous Windows, choisissez **Français** pendant l’installation. Dualink s’ouvrira en français. Pour utiliser la langue de Windows, choisissez **Système** sous **Langue**.

## Première connexion

1. Ouvrez [Dualink sur Windows](docs/install.md) et [Dualink sur votre console](https://github.com/DualinkHQ/Dualink/blob/main/apps/3ds/README.md). Veillez à ce que les deux appareils soient sur le même réseau local (LAN) de confiance.
2. Sur la 3DS, choisissez **Afficher sur PC**. Lancez votre jeu depuis le menu HOME, puis choisissez **Diffusion 3DS** sur le PC. Dualink remplit automatiquement l'adresse IP d'une console déjà associée. Vous pouvez aussi saisir l'adresse IP sans code PIN. La diffusion nécessite Luma3DS v13 ou une version ultérieure avec le chargeur 3GX. Pour contrôler le jeu depuis le PC, activez **InputRedirection** dans le menu Rosalina de la 3DS. Quand l'image apparaît, appuyez sur **F8** dans Dualink sur le PC.
3. **Contrôler le PC** lance l'association ou attend un appareil déjà associé. Choisissez aussi **Contrôler le PC** sur la console. Saisissez le code PIN à quatre chiffres lors de la première utilisation et autorisez la console sur le PC. L'écran sélectionné est partagé automatiquement après validation. L'audio et le contrôle restent des autorisations distinctes. Ctrl+Shift+F12 arrête toutes les sessions.
4. Quittez le plein écran avec Échap, F11 ou le bouton **Retour** qui apparaît au mouvement de la souris. En mode **Console seule**, faites glisser avec le clic droit pour déplacer la fenêtre et utilisez la molette pour la redimensionner.
5. Le trafic NTR et Luma n'est pas chiffré. N'exposez pas ces services sur Internet.

## Affichage des écrans de la 3DS et commandes

Dans **Diffusion 3DS**, choisissez **Console 3D**. La [vue console](docs/console.md) affiche les deux écrans en direct sur l'un des six modèles orientables. Réglez les couleurs de la coque et l'angle d'ouverture. Avec **Console seule**, seule la console apparaît sur un fond transparent. Dans **Manette**, cliquez sur un bouton de la console pour lui attribuer une commande sur le PC. Installez la même version de Dualink sur les deux appareils pour détecter l'ouverture et la fermeture du clapet.

**PC à distance → Faible latence** est activé par défaut. Ce mode vise jusqu'à 60 fps en adaptant la compression et le niveau de détail sur le PC. Pendant le partage, comparez les cadences d'envoi et de décodage. Le temps d'aller-retour d'une image inclut l'encodage, le transport, le décodage et la réponse, sans le rafraîchissement de l'écran. Désactivez **Faible latence** pour régler les limites manuellement. Les débits réels dépendent de la capture, du Wi-Fi et des performances de la console.

Modifiez les deux pages de raccourcis dans **Raccourcis**. Dans **Fichiers**, choisissez un dossier sur le PC, connectez une console et faites glisser des fichiers entre les deux listes ou utilisez le bouton de transfert directionnel. Le dossier PC peut être changé sans reconnexion. Seuls les éléments situés directement dans ce dossier sont partagés.

## Mises à jour et configuration Windows

Après l'installation, choisissez la langue, les mises à jour automatiques, le lancement à l'ouverture de session, le raccourci sur le bureau et la réduction dans la zone de notification.

Si vous activez **Réduire dans la zone de notification à la fermeture**, la session reste active quand vous fermez la fenêtre. Les mises à jour automatiques se téléchargent en arrière-plan et s'installent lorsque vous quittez Dualink. Pour quitter l'application, faites un clic droit sur son icône dans la zone de notification et choisissez **Quitter**.

La 3DS recherche les mises à jour depuis l'écran d'accueil de Dualink. Choisissez **Mises à jour → Installer la mise à jour** pour mettre à jour la version CIA ou remplacer le fichier 3DSX. Consultez les [instructions de mise à jour](docs/updates.md).

## Affichage à distance du PC

Mettez à jour les deux applications. Choisissez l'écran avant de vous connecter. Le partage démarre dès qu'une connexion à distance au PC est autorisée. Désactivez **Partager l’image** pour mettre l'image en pause pendant la session. Sur la 3DS, utilisez **Vue** pour ajuster, remplir, zoomer, suivre le curseur ou déplacer la vue. Pour utiliser les boutons d'écran précédent et suivant, activez **Autoriser la 3DS à changer d’écran** sur le PC. Le changement est limité aux écrans entiers pour la session en cours. Si le contrôle du PC est autorisé sans restriction d'application, le curseur se déplace au centre du nouvel écran.

## Langue et animations

Choisissez **Paramètres → Langue** sur le PC, ou **Langue** sur l'écran d'accueil de la 3DS ou dans l'onglet **Paramètres**. Chaque appareil garde en mémoire son propre choix parmi English, 日本語, 한국어, 简体中文, 繁體中文 ou Français. La console portable utilise la langue du système au premier démarrage, ou l'anglais si elle n'est pas prise en charge.

Sur le PC, utilisez les flèches directionnelles et Entrée pour naviguer dans le menu HOME. Désactivez **Paramètres → Animations** pour arrêter le mouvement du ciel et les transitions. Une petite [police de secours](licenses/Noto.txt) est incluse pour les systèmes sans police CJK. Pour actualiser le sous-ensemble de caractères après avoir modifié les traductions, utilisez `python scripts/ui-font.py path/to/NotoSansCJKjp-Regular.otf` avec fonttools 4.65.0 et la [même version figée de la police que sur la console portable](https://github.com/DualinkHQ/Dualink/blob/main/apps/3ds/README.md#display-language).

## Plusieurs appareils

Utilisez **Ajouter un appareil** sur l’écran d’accueil pour chaque console supplémentaire. Associez-la avec un PIN ou enregistrez une IP pour l'affichage uniquement. Sélectionnez l'appareil avant de vous reconnecter. **Gérer** permet de renommer ou de supprimer cette console. Changer d'appareil met fin à la session en cours après confirmation et désactive le contrôle et le partage. Les clés d'association, les adresses, les couleurs de coque et les dossiers partagés sont conservés par appareil.

## Compatibilité

| Cible | Conditions |
| --- | --- |
| New 3DS / XL, New 2DS XL | Repli JPEG, essai expérimental du H.264 via MVD, commandes supplémentaires si disponibles |
| Old 3DS / XL, 2DS | JPEG et mode manette. Les performances de la diffusion varient selon le jeu |
| Windows 11 x64 | MSVC, Qt Quick, bouclage WASAPI, SendInput pour les cibles sans élévation de privilèges |
| macOS 13+ | Autoriser l'enregistrement de l'écran et Accessibilité. Builds non signés |
| Linux | X11/XTest pour les entrées, source moniteur PulseAudio, uinput facultatif. La capture sous Wayland dépend du portail. L'injection XTest y est désactivée |

Dualink est indépendant de Nintendo. Il n'installe aucun pilote. La prise en charge facultative d'une manette virtuelle sous Windows vérifie la présence d'un client et d'un pilote ViGEm déjà installés sur le système. Ce pilote abandonné n'est pas inclus. Les modes de compatibilité DS, DSiWare et GBA ne sont pas pris en charge par le visualiseur de jeu.

## Build

Windows x64, PowerShell 7, Visual Studio Desktop C++, Windows SDK, Python 3.10+, CMake 3.28+, Ninja, Qt 6.8.3 officiel MSVC 2022 x64. Exécutez ces commandes depuis la racine du dépôt.

```powershell
./scripts/setup.ps1
./scripts/build.ps1
./scripts/check.ps1
./scripts/dev.ps1
./scripts/package.ps1
```

Sur les autres systèmes de bureau, définissez `CMAKE_PREFIX_PATH` sur le préfixe Qt et lancez `cmake --preset desktop`, `cmake --build --preset desktop`, `ctest --preset desktop`, `cmake --install out/pc`. Linux a besoin des paquets de développement X11, Xtst et PulseAudio. La [CI](https://github.com/DualinkHQ/Dualink/blob/main/.github/workflows/desktop.yml) liste les dépendances exactes. Le protocole partagé utilise C++17 et les cibles de bureau utilisent C++20. DevkitARM utilise un build séparé dans [apps/3ds](https://github.com/DualinkHQ/Dualink/tree/main/apps/3ds). Compilez depuis ce dossier avec `make` dans l'environnement devkitPro documenté.

Pour compiler sous WSL, exécutez `./apps/3ds/build.ps1`. Vous pouvez aussi suivre les instructions relatives au conteneur dans le [guide de la console](https://github.com/DualinkHQ/Dualink/blob/main/apps/3ds/README.md).

[Diffusion 3DS](docs/viewer.md) · [Résultats des tests](docs/verification.md) · [Protocole réseau](docs/wire.md) · [Tests sur console](docs/3ds-verification.md)

L'application de bureau et le protocole partagé sont sous licence [MIT](LICENSE). L'application pour la console portable est sous licence [GPL-2.0-only](https://github.com/DualinkHQ/Dualink/blob/main/apps/3ds/LICENSING.md). Les conditions de licence des composants tiers figurent dans le dossier [licenses](licenses) et dans les [mentions légales de la console portable](https://github.com/DualinkHQ/Dualink/blob/main/apps/3ds/third_party/NOTICE.md).
