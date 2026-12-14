# Emulateur M12



Emulateur hardware d'un Minitel 12 Philips



## Utilisation



### Prérequis



* Un processeur avec une puissance de calcul par coeur suffisante (testé avec un i5 6400T: 50% d'utilisation d'un coeur logique) et avec un minimum de 2 coeurs logiques de préférence
* Un ordinateur supportant OpenGL version 3.3 au minimum ou une implémentation logicielle d'OpenGL comme [Mesa3D for Windows](https://fdossena.com/?p=mesa/index.frag) ou [LLVMpipe](https://github.com/jakoch/rasterizers) sous Windows (nécessite un processeur plus puissant et/ou plus de coeurs logiques)
* Un système d'exploitation compatible: Windows (Windows 7 au minimum avec la mise à jour [KB2999226](https://www.microsoft.com/fr-FR/download/details.aspx?id=49093)) ou Linux (avec quelques changements, l'émulateur peut fonctionner sous MacOS, ReactOS ou une distribution BSD mais il manque des outils et des connaisances)



## Compilation



### Prérequis



* Un compilateur gcc ou llvm (gcc de préférence) (pour windows mingw-w64)
* CMake
* Ninja (par défaut)
* NSIS installé et configuré pour empaqueter un installateur Windows
* appimagetool installé et configuré pour empaqueter une appimage
* MbedTLS, OpenSSL ou LibreSSL installé (sauf Windows où MbedTLS est téléchargé automatiquement)
* Les dépendances de GLFW (pour toutes les distributions excepté Windows / voir: https://www.glfw.org/docs/latest/compile.html)



### Scripts



Pour simplifier la compilation et l'empaquetage, plusieurs scripts sont fournis:

* build\_appimage.sh pour créer une appimage
* build\_deb.sh pour créer un paquet .deb
* build\_installer.bat pour créer un instalateur
* build\_portable.bat pour créer un exécutable portable
* build\_portable\_XP.bat pour créer un exécutable portable 32bit compatible avec Windows XP (expérimental)
* build\_test.bat pour itérer facilement et tester le code



## Dépendances



* Dear ImGui pour l'interface graphique des paramètres (inclus et compilé automatiquement)

  * GLFW pour simplifier l'affichage et le clavier (téléchargé et compilé automatiquement)

    * glad et les définitions KHR pour charger OpenGL (inclus et compilés automatiquement)
    * d'autres dépendances en fonction de la distribution (doivent être installées préalablement)
* cJSON pour l'enregistrement des paramètres (inclus et compilé automatiquement)
* IXWebsocket pour se connecter avec des websockets (téléchargé et compilé automatiquement)

  * MbedTLS, OpenSSL ou LibreSSL pour se connecter avec des websockets sécurisés (doit être installé préalablement)
* miniaudio pour simplifier la gestion des entrées/sorties audio (inclus et compilé automatiquement)
* d'autres dépendances liées au compilateur et à la distribution (inclus avec le compilateur)



## Structure du code



Arborescence du code:

* src: code et fichiers sources

  * circuit: relatif au code simulant les parties du minitel
  * desktop: relatif à des spécificités de la distribution
  * autres dossiers: dépendances
  * main.cpp: point d'entrée
  * main\_circuit.cpp: point d'entrée pour le thread de la simulation / défini les connexions entre les composants simulés et lance la simulation
  * main\_video.cpp: point d'entrée pour le thread de l'interface graphique / gère le thread audio, et s'occupe des entrées sorties et de l'interface
  * autres fichiers: non classé
* include: définitions et code

  * circuit: relatif au code simulant les parties du minitel
  * video: relatif à l'affichage et l'UI
  * io: relatif à du code pour l'adaptation des entrées/sorties
  * desktop: relatif à des spécificités de la distribution
  * compiler: relatif à des spécificités du compilateur
  * autres dossiers: dépendances
  * autres fichiers: non classé
* install: dossier contenant l'exécutable créé par build\_test.bat et ses fichiers
* out: dossier contenant les paquets créés par les autres scripts



## Incompatibilités et portage



* ReactOS / Windows XP (pour l'instant impossible):

  * GLFW 3.5 ne supporte plus Windows XP &rarr; Solution: Utiliser GLFW 3.4
  * dwmapi.dll n'existait pas sous Windows XP (utilisé seulement pour colorer la fenêtre) &rarr; Solution: Suprimer la partie du code qui l'utilisait ou charger dynamiquement la bibliothèque
  * Un compilateur prenant en charge Windows XP est nécessaire (ex: https://github.com/redpanda-cpp/mingw-lite/releases)
  * Il me manque un environnement pour pouvoir tester l'application (Mesa3D for Windows n'est pas compatible avec Windows XP)
  * L'ajout de la variable d'environnement MESA_GL_VERSION_OVERRIDE=3.3 sous RéactOS permet le démarage de l'application mais dans VirtualBox le système ne fonctionne qu'avec un coeur logique qui rend l'executable non réactif.
* MacOS:

  * Il me manque de quoi compiler et créer des paquets pour MacOS ainsi que d'un environnement pour pouvoir tester l'application (https://github.com/tpoechtrager/osxcross / https://github.com/phracker/MacOSX-SDKs / https://www.darlinghq.org/)
* Distributions BSD:

  * Il n'y a pas de problèmes à première vue, il faut juste que j'étudie comment configurer CMake pour créer un paquet compatible
