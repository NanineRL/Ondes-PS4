<img src="assets/icon0.png" width="104" alt="Logo Ondes">

# Ondes — Twitch sur PS4

[English](README.md) · **Français**

Pour passer en français, ouvre **R3 → Settings → Language** et choisis **Français**. La version 1.53 mémorise aussi ton écran d’accueil et la qualité préférée.

Lecteur indépendant de directs publics Twitch pour PlayStation 4 avec GoldHEN. L’application fonctionne sur la console, sans PC. La connexion à Twitch est facultative.

![Depuis Suivis, lancement d’un direct puis passage de 480p à 360p dans le menu Qualité vidéo](assets/apercu-ondes.gif)

*15 secondes dans Ondes 1.51, avec une chaîne de démonstration.*

**[Télécharger le PKG](https://github.com/NanineRL/Ondes-PS4/releases/latest/download/Ondes-PS4.pkg)** · [Guide d’installation](dist/Installation.txt) · [Toutes les versions](https://github.com/NanineRL/Ondes-PS4/releases)

[![Faire un don pour m’acheter un café sur Ko-fi](https://img.shields.io/badge/Faire%20un%20don-Pour%20m%E2%80%99acheter%20un%20caf%C3%A9-58E8CC?style=for-the-badge&logo=kofi&logoColor=white&labelColor=25233E)](https://ko-fi.com/naninerl)

## Installation

**La clé USB est facultative, même pour la première installation.** Télécharge le [dernier PKG](https://github.com/NanineRL/Ondes-PS4/releases/latest/download/Ondes-PS4.pkg) sur ton ordinateur, puis choisis la méthode qui te convient. Ferme Ondes si l’application est ouverte.

### Avec FileZilla, sans clé USB

1. Connecte ton ordinateur et ta PS4 au même réseau local de confiance.
2. Sur la PS4, active le serveur FTP de [GoldHEN](https://github.com/GoldHEN/GoldHEN) et relève l’adresse IP de la console.
3. Sur l’ordinateur, ouvre [FileZilla Client](https://filezilla-project.org/). Dans la barre de connexion rapide, saisis l’adresse IP de la PS4 dans **Hôte** et `2121` dans **Port**. Laisse les champs d’identifiant et de mot de passe vides, puis clique sur **Connexion rapide**.
4. Dans le panneau de droite, ouvre `/data/pkg`. Si nécessaire, crée le dossier `pkg` dans `/data`. Fais glisser `Ondes-PS4.pkg` du panneau de gauche vers ce dossier.
5. Attends la fin du transfert, déconnecte FileZilla et désactive le serveur FTP sur la PS4.
6. Dans GoldHEN, sélectionne la source interne `/data/pkg`, ouvre **Package Installer** et choisis `Ondes-PS4.pkg` pour l’installer.

### Avec une clé USB

Copie `Ondes-PS4.pkg` à la racine d’une clé USB exFAT ou FAT32. Branche-la sur la PS4, sélectionne la source USB dans GoldHEN et installe le fichier avec **Package Installer**.

## Compatibilité

[Tableau de compatibilité PS4 et formulaire de test](COMPATIBILITY.md)

La version 1.53 utilise le même identifiant `ONDE00001` et le même fichier de favoris que les versions précédentes.

La version 1.53 a été testée sous Windows avec des sorties virtuelles. Le paquet a passé les contrôles d’intégrité. L’installation et les performances de cette version sur PS4 14.02 restent à confirmer.

## Mises à jour sans clé USB

Si tu utilises la 1.30, installe directement la 1.53 avec ta méthode habituelle.

Dès la 1.40, Ondes recherche les versions stables sur GitHub au démarrage. Depuis l’accueil, appuie sur R3, choisis « Mise à jour » puis valide avec Croix. Si une version est disponible, appuie sur Croix pour la télécharger. Une seconde pression annule le téléchargement en cours.

Attends la confirmation « PKG vérifié ». Ferme Ondes, sélectionne la source interne /data/pkg dans GoldHEN puis lance l’installation du fichier Ondes-vX.YY.pkg avec Package Installer. Cette étape reste manuelle.

Il faut une version de [GoldHEN](https://github.com/GoldHEN/GoldHEN/releases) compatible avec cette source interne. Pour publier une mise à jour, utilise une version stable au format `vX.YY` et joins `Ondes-PS4.pkg`. Ondes contrôle la taille, l’identifiant et l’empreinte SHA-256 fournie par GitHub.

![Écran de mise à jour](dist/Mise-a-jour.png)

## Compte Twitch et recommandations

![Connexion par QR code avec un code fictif](dist/Compte.png)

1. Depuis l’accueil, ouvre R3 → Compte → Se connecter. L’identifiant public de l’application est intégré.
2. Scanne le QR code pour transmettre le code à Twitch. Sinon, ouvre [twitch.tv/activate](https://www.twitch.tv/activate) sur ton téléphone, saisis le code affiché à la télé puis autorise la lecture de tes suivis. N’entre jamais de mot de passe, de jeton ou de secret dans Ondes.
3. À l’accueil, utilise L1 ou R1 pour passer de **Suivis** à **Pour toi**. L3 actualise le fil. Dans Compte, Carré déconnecte la session.

Suivis affiche jusqu’à 18 chaînes suivies en direct. Pour toi cherche d’autres directs dans cinq catégories au maximum parmi les 100 premiers suivis en direct. Si tous sont hors ligne, Ondes consulte les catégories de dix chaînes suivies. La sélection dépend de ces catégories et de l’ordre des résultats Twitch. Elle peut différer des recommandations du site.

Avant de scanner le code, L1 dans Compte active « Rester connecté ». Le jeton de renouvellement est conservé dans la sauvegarde Ondes du profil PS4 et effacé à la déconnexion. Le lecteur vidéo utilise toujours les directs publics. Les favoris et les chaînes récentes restent communs à la console. Tu peux aussi retirer l’autorisation dans les [connexions Twitch](https://www.twitch.tv/settings/connections).

## Regarder un direct

Le joystick gauche et les flèches permettent de parcourir les menus, la grille et le clavier. Maintiens une direction pour faire défiler les choix. L’accueil affiche les chaînes francophones ou mondiales par groupes de six. Triangle ouvre le clavier de recherche. Les correspondances locales apparaissent immédiatement. Avec un compte connecté, trois caractères lancent la recherche Twitch. R1 sélectionne les suggestions, gauche et droite changent de chaîne et Croix lance le direct. Dans Favoris, les chaînes en direct passent en tête. L3 actualise leur statut. Utilise le nom de la chaîne sans @, puis appuie sur R2 ou OPTIONS. Carré efface une lettre, L2 vide le champ et Rond revient au menu. Le menu latéral donne accès aux favoris et aux chaînes récemment regardées.

| Pendant le direct | Action |
| --- | --- |
| Croix | Pause ou reprise |
| OPTIONS | Choix de la résolution disponible, jusqu’à 1080p |
| L1 / R1 | Changement rapide de qualité |
| Gauche / Droite | Reculer ou avancer d’environ 10 secondes |
| L2 / R2 | Reculer de 30 secondes ou revenir au direct |
| Haut / Bas, Triangle | Volume et sourdine |
| Carré | Ajouter ou retirer un favori |
| R3, Rond | Afficher les commandes ou quitter le direct |

![Clavier de recherche et navigation à la manette](dist/Recherche.png)

La lecture prend en charge les flux H.264 et AAC en MPEG-TS ou MP4 fragmenté. Le lecteur peut ignorer les publicités signalées dans la liste HLS. Une pause est possible pendant une coupure. Les promotions intégrées et les annonces sans marqueur peuvent rester visibles. Aucun abonnement Turbo n’est activé. L’interface de lecture utilisée est non officielle et peut changer.

## Optimisations

Depuis la 1.40, quand un titre défile, Ondes ne redessine que la bande de texte concernée. La vérification des mises à jour se déroule en arrière-plan et le téléchargement écrit directement sur le disque.

- Les images du catalogue sont chargées à la demande et conservées en mémoire pendant la navigation.
- La conversion vidéo écrit directement dans la surface d’affichage. La pause conserve une référence vers la dernière image décodée.
- Le décodeur partage les segments avec le cache de lecture différée. La fenêtre est limitée à 120 secondes, 64 Mio ou 96 segments. Changer de qualité ramène au direct.
- Le fichier des caractères et des pictogrammes passe de 4 194 304 à 412 580 octets grâce à une compression sans perte.

## Compilation sous Windows x64

Utiliser PowerShell 7.4 ou ultérieur, LLVM avec clang et ld.lld dans le PATH ou dans le dossier standard, .NET 6 ou ultérieur, tar et curl. Les scripts récupèrent les outils manquants dans `.tools` et vérifient les empreintes des archives téléchargées.

```powershell
./setup.ps1
./build.ps1
```

Le script assemble `dist/Ondes-PS4.pkg` avec OpenOrbis 0.5.4 et PkgTool. L’identifiant est ONDE00001. Le paquet peut changer d’empreinte à chaque compilation. Pour recréer l’icône et l’atlas de texte et de pictogrammes, utiliser Python avec Pillow et lancer `python assets.py`. Les fichiers générés sont fournis.

## Vérification

```powershell
./tests/run.ps1
./tests/run.ps1 -Live
```

L’option `-Benchmark` compare le rendu d’une même image 720p vers une surface 1080p avec et sans copie intermédiaire. Chaque série comporte 100 images après échauffement. Les sommes de contrôle des pixels permettent de comparer les sorties. Ces mesures sur PC excluent le réseau, le décodage et le son.

Les tests couvrent le chargement à la demande, le défilement des titres, la pause audio et vidéo, le volume, le changement de résolution décodée, le retour au direct, le dépassement de la fenêtre de lecture et les commandes de navigation. Le premier test vérifie les listes HLS, les dates, les marqueurs publicitaires, la sélection de qualité et le rejet des formats non pris en charge. Le scénario local présente une mire vidéo, simule une coupure, vérifie la reprise et compte les requêtes vers le segment publicitaire. L’option `-Live` lit brièvement un direct francophone et écrit les captures de l’accueil et du lecteur dans `build/home.bmp` et `build/live-menu.bmp`. Le test Windows utilise WinHTTP, FFmpeg 5.1.2 et les sorties virtuelles SDL. La version PS4 utilise les bibliothèques réseau de la console, SDL2 pour PS4 et FFmpeg 5.0. Les contrôles de paquet et les tests Windows ne valident pas le fonctionnement sur console.

## Composants et références

- [QR Code generator 1.8.0 de Project Nayuki](https://github.com/nayuki/QR-Code-generator/tree/v1.8.0/c), licence MIT.

- [OpenOrbis 0.5.4](https://github.com/OpenOrbis/OpenOrbis-PS4-Toolchain/releases/tag/v0.5.4) et [SDL2 pour PS4](https://github.com/OpenOrbis/SDL-PS4) pour la compilation, les entrées, l’affichage et l’audio.
- [FFmpeg 5.0](https://ffmpeg.org/releases/ffmpeg-5.0.tar.xz), [zlib 1.3.1](https://zlib.net/fossils/zlib-1.3.1.tar.gz) et [bzip2 1.0.6](https://sourceware.org/pub/bzip2/bzip2-1.0.6.tar.gz) via les [ports PacBrew](https://github.com/PacBrew/ps4-openorbis-portlibs). Les sources de l’application et les scripts de liaison sont fournis pour permettre la recompilation.
- [cJSON 1.7.19](https://github.com/DaveGamble/cJSON/tree/v1.7.19) et [Manrope](https://github.com/google/fonts/tree/main/ofl/manrope). Les notices sont dans `third_party`.
- [Module Twitch de Streamlink](https://github.com/streamlink/streamlink/blob/master/src/streamlink/plugins/twitch.py) consulté pour les paramètres de lecture publique et les marqueurs HLS. La compatibilité avec cette interface web non officielle peut évoluer.
