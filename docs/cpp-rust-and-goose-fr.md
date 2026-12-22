# UNE COMPARAISON POUR QUATRE SORTES DE PRODUIT AVEC :

# C++, Rust et Goose.

![Rust, C++ et Goose](figures/intro.jpg)

Ce document est une comparaison de performance pour quatre produits : une application qui tient une base de données, un jeu 3D sur PC, un WebAssembly sur ce PC, et le même jeu WebAssembly sur un téléphone. Les scores sur PC de ce document ont été mesurés sur une seule machine Windows. La section 6 est la catégorie téléphone, et la section 7 a les résultats finaux.

Je suis David Deschenes. Je travaille comme artiste technique (cw) chez Meta, et je code mon moteur 3D les fins de semaine depuis quelques années. J'ai passé plus de vingt ans dans la 3D temps réel : programmeur principal du moteur Decoy3D et directeur de l'Institut Desgraff. J'ai été programmeur moteur senior chez Felix & Paul (FnP), Technicolor et Ford, et j'ai enseigné au collège Cestar et à l'institut Grasset. Le parcours plus long se trouve à [linkedin.com/in/david-deschenes-a31a143](https://linkedin.com/in/david-deschenes-a31a143). J'étais curieux de mettre en banc d'essai C++, Rust et Goose à cause de ce moteur et parce que je travaille dans l'industrie. Je voulais partager le travail avec d'autres développeurs. Ce document a été traduit par une IA. J'accueille les commentaires constructifs et les révisions sur le dépôt.

Wouter van Oortmerssen a conçu Goose : le langage, la conception du compilateur et les normes de codage. Claude Fable a implémenté le compilateur et a écrit les bancs d'essai, les exemples et la documentation à partir de cette conception. Ce partage est la ligne des auteurs dans le dépôt Goose. Van Oortmerssen a aussi conçu Lobster et FlatBuffers, et il est l'auteur d'Amiga E, de FALSE et du moteur Cube. Chez Google, il a travaillé sur les outils WebAssembly pour l'équipe V8, y compris le backend LLVM, WABT, Binaryen et l'outil wasm-decompile. En octobre 2020, le WebAssembly Community Group l'a nommé champion de Memory64, l'extension mémoire 64 bits, et il l'a implémentée dans ces outils. Il n'est pas l'auteur de WebAssembly lui-même. Le format d'origine était une conception conjointe d'ingénieurs chez Mozilla, Google, Microsoft et Apple. L'article de 2017 qui le présente nomme Luke Wagner, Andreas Rossberg, Ben Titzer, JF Bastien, Alon Zakai, Andreas Haas, Derek Schuff, Dan Gohman et Michael Holman.

Cette étude démontre quel langage convient à quatre produits que le marché livre vraiment. Une application, ici, passe son temps à construire, parcourir et libérer des données à taille variable. Un programme de jeu natif passe son temps à écrire 262,144 matrices de rotation et à les remettre au GPU. Un jeu WASM sur PC est ce même programme, compilé par une seule chaîne d'outils et téléchargé avant la première frame sur ce PC. Un jeu WASM sur téléphone est ce même module ouvert sur un téléphone, où le FPS (images par seconde) de la grille de l'étude est la mesure. Les quatre charges de travail exposent des choses différentes, et le langage gagnant change avec le type de produit.

## Cet ordinateur

Scores sur ce PC.

| Processeur | Graphiques | Mémoire | Système |
|---|---|---|---|
| Intel Core i9-14900KF | NVIDIA GeForce RTX 5080 | 192 GB DDR5-5333 | Windows 11 Pro |
| 24 cœurs, 32 threads | 16 GB, pilote 617.42 | 4 x 48 GB Kingston | 64 bits |

L'application de comptabilité ne dessine pas en 3D. Le jeu sur PC et le jeu navigateur utilisent le GPU. Les tests de l'application ont tourné le 18 décembre 2026, l'un après l'autre. Les Figures 1, 2 et 3 sont des captures des tests sur ce PC pendant qu'ils tournaient sur ce PC. La Figure 4 est la page téléphone.

## 1. Ce que mesure chaque mode

L'application est une seule base de données, écrite une fois dans chaque langage, chacun dans son style optimisé ordinaire. L'application de jeu est une seule scène de cubes en rotation. Le programme en mode navigateur est cette scène encore, sous un seul compilateur WebAssembly.

**Tableau 1.** Trois charges de travail sur un seul ordinateur. La catégorie téléphone est la section 6, donc ce n'est pas une colonne de ce tableau. Les résultats complets sont dans la section 7.

| | Application | Jeu natif | Jeu WASM |
|---|---|---|---|
| Charge de travail | Deux millions d'ordres. Noms et listes d'articles à taille variable, puis un dictionnaire par client et par sku. | 262,144 cubes en rotation, 3,145,728 triangles. OpenGL 4.5, 1280 x 720, vsync désactivé. Une écriture des matrices 4x4 par frame, puis un envoi de 16 MB. | Les mêmes cubes, les mêmes 3,145,728 triangles, et la même écriture des matrices, dessinés avec WebGL2 dans Chrome. Vsync désactivé. Le navigateur télécharge le module avant l'exécution. |
| Machine | Ce PC. Le GPU est inactif. L'horloge est à l'intérieur du processus et couvre la construction, l'agrégation, la somme de contrôle et la libération. | Ce PC et ce GPU. Une exécution de chaque programme, dans l'ordre C++, Rust, Goose, avec une pause entre eux. Les trois chargent VCRUNTIME140.dll. | Ce PC, à travers Chrome et ANGLE sur Direct3D 11. Rendu matériel, confirmé dans chaque journal. |
| Compilateur | MSVC 19.42.34436, /O2, AVX2, génération de code à l'édition de liens. rustc 1.100.0, fat LTO, CPU natif. Goose v2026.6 à -O2. Le C généré de Goose est /O2 sans AVX2 et sans génération de code à l'édition de liens. | MSVC 19.42, /O2, AVX2, génération de code à l'édition de liens pour C++. rustc 1.100.0, fat LTO, CPU natif, panic abort. Goose v2026.6 à -O2, puis les mêmes trois fichiers encore avec /MD pour que le runtime C corresponde à C++ et à Rust. | Emscripten 7.0.5. Les trois à -O3 -msimd128. C++ et Goose aussi -flto. Rust n'a pas d'optimisation à l'édition de liens à travers la frontière Rust/C. Le commutateur fast-math a été laissé désactivé pour que les matrices restent comparables. |
| Score | Deux passes. Chaque passe écarte deux échauffements et garde la meilleure des trois suivantes. Le score dans le tableau d'attribution est la passe observée dans une fenêtre de console à 11:40. La passe de 11:36 est rapportée à côté. | Démarrage de 2 secondes, puis mesure pendant 10 secondes. CPU pendant l'écriture des matrices, frame entière, compteur GPU (timer), FPS, CPU du processus, utilisation GPU, puissance GPU, taille de l'exécutable. Le Tableau 5 est la passe où les trois partagent le runtime Visual C dynamique. Le Tableau 6 est une deuxième passe de 10 secondes : le sinus est écrit dans chaque langage, et ces fichiers n'importent pas VCRUNTIME140.dll. L'attribution du produit utilise le Tableau 5. | Deux passes séparées de la même mesure de 10 secondes, encore C++ puis Rust puis Goose. La deuxième passe est celle observée à l'écran. Le temps jusqu'à la première frame est mesuré sur les mêmes modules, dans le Tableau 10. Le téléchargement téléphone y est un calcul 4G, parce que le transfert localhost a été retiré. |

## 2. Mode application

Le programme construit une base de données à partir d'un seul flux xorshift32, graine 305419896, puis parcourt la base de données dans l'ordre. L'argument est le nombre d'ordres. L'omettre construit 200,000 ordres, un contrôle court que le programme tourne. Les deux passes officielles ont été lancées avec 2,000,000, et ce sont les temps ci-dessous. Il y a 20,000 identifiants client et 5,000 identifiants sku. Chaque ordre a 1 à 8 articles. Un nom de client fait 4 à 11 lettres, un encodage en base 26 de l'identifiant client, donc les 20,000 identifiants restent distincts. Un sku fait 4 à 8 lettres, un s suivi d'un encodage en base 26 de l'identifiant sku, donc les 5,000 identifiants restent distincts. La quantité va de 1 à 20 et le prix de 50 à 20,049 cents.

La deuxième passe mélange chaque identifiant d'ordre, chaque nom, chaque quantité et chaque prix dans une seule somme de contrôle FNV-1a 64 bits, dans l'ordre de la base de données, et totalise les ordres, les articles et les cents par client et par sku. Le client gagnant et le sku gagnant sont ceux qui ont le plus de cents, et une égalité va au nom le plus petit dans l'ordre lexicographique. L'ordre d'itération des maps ne fait pas partie de la somme de contrôle.

Chaque processus, échauffement et mesuré, a imprimé la même ligne : orders 2000000, items 9004025, grand cents 949976039071, customers 20000, skus 5000, top customer zicaa at 70549564 cents, top sku snfeaa at 210598904 cents, FNV 17276597071896359801. Les trois langages ont fait le même travail.

**Figure 1.** Le test de la base de données sur ce PC. Une exécution en direct de C++, Rust et Goose à 2,000,000 ordres. Une seule exécution bouge de quelques pour cent. Les passes notées sont le Tableau 2 et le Tableau 3.

![Figure 1. Le test de la base de données sur ce PC.](figures/figure-1-order-book.png)

C++ réserve le vecteur de données et les deux maps. Les noms sont assez courts pour vivre à l'intérieur de l'objet std::string, et les clés des maps sont des vues sur ces chaînes. Rust réserve de la même façon. Chaque nom Rust est sa propre allocation sur le tas, et les clés des maps sont des emprunts de ces chaînes. Goose stocke chaque ordre comme un seul enregistrement à taille variable, lettres et articles en ligne, sur un tableau à croissance seule. Ses dictionnaires sont réservés pour 20,000 et 5,000 entrées, et les clés sont des tranches dans la base de données. Les programmes C++ et Rust utilisent leurs bibliothèques standard. Une arène séparée, écrite à la main, ne faisait pas partie de cette exécution. Goose compile aussi un petit fichier C à côté du programme généré, et ce fichier ne fait que lire le pic de mémoire. Le C généré de Goose est la construction optimisée ordinaire du compilateur.

L'horloge démarre avant la construction de la base de données et s'arrête après la libération de la base de données. La ligne BENCH est hors de cette horloge. Le pic est la plus grande quantité de RAM que le processus a vraiment utilisée. Le nombre est lu après la libération de la base de données, et cette libération n'efface pas le pic. Goose demande à Windows un grand bloc de mémoire pour ses données. Cette demande n'est pas de la RAM en usage. Le pic ci-dessous est la RAM vraiment utilisée, prise sur le même compteur Windows dans les trois programmes.

**Tableau 2.** Passe observée, fenêtre de console, 11:40. Deux échauffements écartés. La meilleure valeur de chaque ligne est marquée.

| | C++ | Rust | Goose |
|---|---:|---:|---:|
| Exécution mesurée 3, ms | 1050.774 | 967.750 | **514.833** |
| Exécution mesurée 4, ms | 1033.687 | 977.077 | **509.881** |
| Exécution mesurée 5, ms | 1051.935 | 971.175 | **525.343** |
| Meilleure des trois, ms | 1033.687 | 967.750 | **509.881** |
| Octets de pic sur cette meilleure exécution | 600,076,288 | 694,050,816 | **247,513,088** |
| Pic, millions d'octets | 600.1 | 694.1 | **247.5** |
| Exécutable, octets | 264,192 | **160,768** | 179,712 |

**Tableau 3.** Passe antérieure, 11:36, même protocole, avant la fenêtre de console. Même somme de contrôle.

| | C++ | Rust | Goose |
|---|---:|---:|---:|
| Meilleure de trois, ms | 1091.496 | 912.925 | **508.809** |
| Octets de pic sur cette meilleure exécution | 600,080,384 | 693,780,480 | **247,517,184** |
| Pic, millions d'octets | 600.1 | 693.8 | **247.5** |

Goose est premier en temps et premier en mémoire dans les deux passes. Sur la passe observée, les meilleurs temps sont 509.881 ms, 967.750 ms et 1,033.687 ms, donc Goose a 2.03 fois la vitesse de C++ et 1.90 fois la vitesse de Rust. Le pic de RAM est 247.5 MB pour Goose, 600.1 MB pour C++ et 694.1 MB pour Rust. C++ utilise 2.42 fois autant de mémoire que Goose, et Rust en utilise 2.80 fois autant. Sur la passe antérieure, les rapports de temps étaient 2.15 et 1.79, et les rapports de mémoire étaient les mêmes 2.42 et 2.80. À l'intérieur des exécutions mesurées observées, C++ a bougé de 1.8 pour cent de sa meilleure à sa plus lente, Rust a bougé de 1.0 pour cent, et Goose a bougé de 3.0 pour cent. D'une passe à l'autre, la meilleure de C++ est passée de 1,091 ms à 1,034 ms et la meilleure de Rust est passée de 913 ms à 968 ms. Goose est resté à 509 ms. L'exécution Goose observée la plus lente, 525 ms, est encore nettement devant l'exécution Rust la plus rapide de cette passe.

L'ordre mémoire et l'ordre du temps ne sont pas le même classement. Goose, puis C++, puis Rust est l'ordre mémoire. Goose, puis Rust, puis C++ est l'ordre du temps. C++ garde ces noms courts à l'intérieur de l'objet string, donc il alloue moins que Rust. Rust finit tout de même la base de données plus tôt que ce C++. Goose garde le nom dans l'enregistrement lui-même, ce qui est la disposition que ce programme est fait pour exposer. Les tailles des exécutables sont toutes petites. Rust est le plus petit des trois binaires d'application, puis Goose, puis C++.

Le Tableau 4 est le lancement, mesuré à part de la base de données. L'horloge court de la création du processus jusqu'à ce que le programme imprime qu'il est entré dans main, et elle s'arrête avant que la base de données commence. L'application ne dessine pas, donc c'est le temps jusqu'à ce que le programme tourne, pas le temps jusqu'à un affichage. Chaque langage a été démarré trois fois avec un nombre d'ordres de un. Le premier démarrage de chaque fichier nouvellement construit était le lent. Les deux démarrages après lui ont atteint main en environ 8 à 13 ms. Aucun téléchargement n'est ajouté. Ces programmes sont déjà sur la machine. Le transfert 4G plus loin dans cette étude ne concerne que le jeu WebAssembly.

**Tableau 4.** Temps jusqu'à ce que l'application tourne. La plus basse valeur de chaque ligne est marquée. L'horloge s'arrête à la première ligne de main, avant la base de données. Le Tableau 2 et le Tableau 3 restent la base de données notée.

| | C++ | Rust | Goose |
|---|---:|---:|---:|
| Entrée dans main, lancement 1, ms | 34.8 | **24.8** | 59.1 |
| Entrée dans main, lancement 2, ms | 10.3 | 13.0 | **8.4** |
| Entrée dans main, lancement 3, ms | 11.8 | 11.3 | **10.4** |
| Médiane d'entrée dans main, ms | 11.8 | 13.0 | **10.4** |

## 3. Jeu 3D sur PC

Chaque langage exécute le même programme. Une grille de 64 x 64 x 64 cubes tourne sur place. Chaque cube a 6 faces, et chaque face a 2 triangles, donc un cube fait 12 triangles. La grille 64 dessine 3,145,728 triangles par frame. La grille 16, utilisée comme contrôle sur téléphone, fait 4,096 cubes et 49,152 triangles. L'espacement est 1.25 et l'échelle du cube est 0.45. La caméra, la perspective à 50 degrés, le test de profondeur, l'élimination des faces arrière, la couleur d'effacement, le maillage et l'éclairage sont la même spécification dans les trois programmes. Chaque frame écrit une matrice 4x4 par cube, 1,048,576 appels au sinus et au cosinus, puis envoie 16,777,216 octets au GPU et dessine. La fenêtre et le contexte OpenGL de Goose vivent dans un fichier C, parce que Goose n'a pas de pointeurs de fonction et ne peut pas être une procédure de fenêtre Win32. La boucle de matrices elle-même est en Goose.

**Figure 2.** Le jeu natif sur ce PC. La fenêtre C++, avec la grille de 64 au cube à l'écran. Rust et Goose ouvrent cette même scène.

![Figure 2. Le jeu natif sur ce PC.](figures/figure-2-native-game.png)

La passe où les trois programmes chargent le même runtime Visual C partagé a tourné l'après-midi du 18 décembre 2026 : C++, puis Rust, puis Goose, avec une pause entre eux. Chacun s'est échauffé pendant 2 secondes et a été mesuré pendant 10 secondes. Les trois exécutables importent VCRUNTIME140.dll et l'Universal CRT, donc le sinus et le cosinus viennent de la même bibliothèque mathématique partagée. C++ et Rust étaient déjà liés ainsi. La construction MSVC ordinaire de Goose demande le runtime C statique, et ce fichier n'importe pas VCRUNTIME140.dll. Pour cette passe, le C généré, le runtime Goose et platform.c ont été compilés de nouveau avec /MD et liés au runtime partagé. Les matrices CHECK correspondaient entre les trois langages, y compris la translation de grille 64 de -39.375. Le pixel central était 160, 70, 27 pour C++ et Rust et 161, 71, 27 pour Goose. Les comptes d'occlusion étaient 8,116,936, 8,116,921 et 8,116,979, et l'erreur GL était 0. L'exécutable Goose du matin, la liaison statique, faisait 240,128 octets et sa frame de 10 secondes était à 205.90 fps. Cette exécution n'est pas dans le Tableau 5, parce que le runtime C n'était pas la même dépendance.

**Tableau 5.** Programme de jeu natif, une exécution de 10 secondes chacune, runtime Visual C dynamique dans les trois. Les cellules ombrées sont le meilleur FPS (images par seconde) et le plus petit exécutable. Le temps GPU est une requête du compteur (timer) lue deux frames plus tard. Le CPU du processus est une part d'un cœur. L'utilisation et la puissance GPU sont des échantillons nvidia-smi pris pendant que le GPU était à 15 pour cent ou au-dessus.

| Langage | FPS | Mise à jour CPU, ms | Frame CPU, ms | GPU, ms | CPU du processus | Utilisation GPU | Puissance GPU | Exécutable |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| C++ | **219.31** | 4.538 | 4.559 | 2.294 | 126.5% | 64% | 76.8 W | **27,136** |
| Rust | 209.13 | 4.759 | 4.781 | 2.294 | 125.7% | 60% | 76.1 W | 139,776 |
| Goose | 211.62 | 4.703 | 4.725 | 2.295 | 127.0% | 62% | 75.9 W | 57,344 |

La carte graphique finit en 2.29 ms dans les trois, pendant que le programme écrit encore les matrices. L'ordre du FPS (images par seconde) est l'ordre du temps passé à écrire les matrices : C++ 4.538 ms, Goose 4.703 ms, Rust 4.759 ms, un écart d'environ cinq pour cent. C++ gagne parce que MSVC avec AVX2 et l'optimisation à l'édition de liens garde la boucle dans les registres. Le C généré de Goose est une boucle SSE2 qui recharge ses pointeurs de pile depuis des globales. Rust utilise des instructions AVX, et il ralentit là où ces instructions rencontrent les appels au sinus et au cosinus. Ces appels entrent maintenant dans la même bibliothèque mathématique partagée dans les trois, donc l'écart restant est la boucle, pas une copie privée du runtime C. Retirer le GPU de cette boucle laisserait le même gagnant. Un jeu livré construit et libère aussi des données à taille variable. Ce travail est la base de données de la section 2, sur ce même PC, et Goose le gagne. La frame chronométrée ici est le temps passé à écrire les matrices, et C++ gagne ce travail.

Regardez la colonne Exécutable du Tableau 5. Ces trois fichiers chargent VCRUNTIME140.dll. C++ fait 27 KB. Goose, construit de la même façon, fait 57 KB et porte encore le runtime du langage Goose. Rust fait 140 KB. Le fichier Goose du matin contenait le runtime C et la bibliothèque mathématique, et c'est pourquoi ce fichier faisait 240 KB. À côté des textures et de l'audio, les trois sont petits. Ces tailles sont les binaires du jeu. Les binaires de la base de données dans le Tableau 2 sont une construction différente.

Le Tableau 5 mesure les trois langages qui appellent la même fonction sinus de la bibliothèque C. Une deuxième passe, le même après-midi, demande ce qui se passe quand chaque langage écrit son propre sinus. La scène ne change pas : la même grille, les mêmes deux angles par cube, et les mêmes quatre évaluations. La fonction change. Chaque langage calcule le sinus et le cosinus avec une réduction de Cody-Waite et le polynôme simple précision de Cephes, les mêmes constantes et les mêmes parenthèses. La réduction multiplie par 4/pi, tronque vers zéro, efface le bit de poids faible après avoir ajouté un, et soustrait une décomposition de pi/4 en trois constantes dont le terme de tête, 0.78515625, est exact en f32. Le polynôme est le minimax de Cephes sur l'argument réduit. Il n'y a pas de table de consultation. Le commutateur fast-math n'a pas été passé, et le fichier C++ a été compilé /fp:precise. Un sinus-cosinus fusionné, qui réduirait chaque angle une seule fois, n'a pas été utilisé, donc la boucle fait encore quatre appels.

Ce polynôme a été comparé au sinus et au cosinus de Microsoft sur chaque 0.0001 radian de -40 à 40, ce qui couvre cette scène. La plus grande erreur absolue était 5.960e-8. Le sinus est resté à 1 ulp près de la fonction de la bibliothèque, et le cosinus à 2 près. Au temps = 1 seconde, les matrices CHECK imprimées des trois programmes à mathématique propre correspondent entre elles à huit décimales, sur chaque élément du cube 0 et du cube 1, y compris la translation -39.375. Une erreur d'environ 6e-8 peut déplacer un dernier chiffre imprimé par rapport au Tableau 5. La translation est la position dans la grille, donc elle est -39.375 dans les deux passes. Le pixel central était 160, 70, 27 pour C++ et Rust et 161, 71, 28 pour Goose. Les comptes d'occlusion étaient 8,116,901, 8,116,216 et 8,116,942. L'erreur GL était 0.

Les trois fichiers notés n'importent pas VCRUNTIME140.dll. C++ a été compilé /MT, avec /O2 /Oi /Ot /GL /arch:AVX2 /fp:precise et l'optimisation à l'édition de liens, vers un fichier séparé, donc l'exécutable du Tableau 5 est resté à 27,136 octets. Rust était le profil release avec target-cpu=native et crt-static, dans un répertoire target séparé, donc son exécutable du Tableau 5 est resté à 139,776 octets. Goose était une construction goose ordinaire de main_ownmath.goose, qui lie le runtime C statique, et cube_bench.exe est resté le fichier du matin de 240,128 octets. dumpbin /DEPENDENTS liste OPENGL32, USER32, GDI32 et KERNEL32 pour les trois. Le fichier Rust liste aussi ntdll et api-ms-win-core-synch. Aucun ne liste VCRUNTIME140.dll. L'écriture des matrices n'appelle pas le sinus de la bibliothèque. Le démarrage, la fenêtre, printf et l'unique racine carrée de la caméra utilisent encore la bibliothèque C statique. Cette écriture des matrices ne demande plus un sinus à cette bibliothèque. Les fichiers font 171,008 octets, 290,304 octets et 236,032 octets.

La passe a utilisé le protocole du Tableau 5 : C++, puis Rust, puis Goose, quatre secondes entre eux, grille 64, deux secondes d'échauffement, dix secondes mesurées. Les échantillons GPU sont nvidia-smi pendant que le GPU était à 15 pour cent ou au-dessus : 39, 40 et 39 échantillons. Les moyennes de ces échantillons sont 72.0 pour cent et 80.7 W, 95.4 pour cent et 88.0 W, et 26.5 pour cent et 53.2 W. Le tableau montre 72, 95 et 26.

**Tableau 6.** Le même programme natif, avec le sinus et le cosinus écrits dans chaque langage et sans import de VCRUNTIME140.dll. Une exécution de 10 secondes chacune, même ordre et même échauffement que le Tableau 5. Le meilleur FPS mesuré et le plus petit exécutable sont marqués. Ce tableau ne remplace pas le Tableau 5.

| Langage | FPS | Mise à jour CPU, ms | Frame CPU, ms | GPU, ms | CPU du processus | Utilisation GPU | Puissance GPU | Exécutable |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| C++ | 250.23 | 3.971 | 3.996 | 2.294 | 127.3% | 72% | 80.7 W | **171,008** |
| Rust | **336.54** | 2.155 | 2.971 | 2.312 | 115.6% | 95% | 88.0 W | 290,304 |
| Goose | 86.65 | 11.506 | 11.541 | 2.299 | 110.7% | 26% | 53.2 W | 236,032 |

La mise à jour de matrices de Rust est tombée de 4.759 ms dans le Tableau 5 à 2.155 ms. La frame, 2.971 ms, se situe maintenant près de la requête GPU de 2.312 ms, et le GPU était occupé à 95 pour cent et 88.0 W. C++ est passé de 4.538 ms à 3.971 ms, et le temps de frame est encore le temps passé à écrire les matrices. Goose est allé dans l'autre sens, de 4.703 ms et 211.62 fps avec le sinus partagé à 11.506 ms et 86.65 fps avec le polynôme écrit en Goose. Le GPU a attendu, à 26 pour cent et 53.2 W. Le désassemblage du polynôme est du vmulss scalaire dans le fichier C++ et du vmulps packé, y compris des multiplications 256 bits, dans le fichier Rust. Les deux fichiers contiennent aussi des multiplications-additions fusionnées scalaires en double. Ces instructions se trouvent dans la bibliothèque C liée statiquement. Les multiplications du polynôme elles-mêmes sont les opérations vmulss et vmulps, et le commutateur fast-math n'a pas été passé.

Les trois programmes suivent les mêmes étapes dans le code source, et les matrices imprimées pour la vérification sont les mêmes. Goose a donc calculé les mêmes matrices, aux décimales qui sont imprimées. Le générateur de code est resté plus lent. Goose abaisse le cast tronquant par gs_f2iwrap, un test d'intervalle puis une conversion, et le code des matrices généré recharge encore ses globales de pile de données. C++ et Rust abaissent ce cast en une seule conversion tronquante, puis mettent l'arithmétique en ligne. Un jeu Goose qui peut appeler la bibliothèque C devrait continuer à l'appeler : le Tableau 5 est ce programme, et c'est le Goose le plus rapide d'environ 2.4 fois sur cette écriture des matrices. Le Tableau 6 n'est pas une raison de retirer la bibliothèque mathématique de la plateforme d'un jeu livré. C'est le coût de ce polynôme quand chaque compilateur est laissé sur ses réglages release ordinaires.

Le Tableau 7 mesure combien de temps on attend avant que le jeu natif montre sa première image. C'était une exécution courte à part, faite le matin. Un print a été exécuté immédiatement après le premier SwapBuffers, et une horloge extérieure a couru de la création du processus jusqu'à cette ligne. La grille était la même scène de 64 au cube. L'exécution a ensuite mesuré pendant 1 seconde et est sortie, donc elle ne remplace ni le Tableau 5 ni le Tableau 6. Le premier lancement de chaque fichier a pris plus longtemps que les deux après lui. Les lancements à chaud se situent entre 144 et 156 ms, et les médianes sont à environ 10 ms l'une de l'autre. C++ et Rust avaient déjà chargé VCRUNTIME140.dll. Les lancements Goose de ce tableau sont le fichier à runtime statique, donc ils ne sont pas l'exécutable du Tableau 5, celui qui charge le runtime Visual C partagé et ils ne sont pas le polynôme du Tableau 6. Le temps jusqu'à la première image n'a pas été mesuré de nouveau. Aucun téléchargement n'est ajouté.

**Tableau 7.** Temps jusqu'à ce que le jeu natif montre sa première image, binaires du matin. La plus basse valeur de chaque ligne est marquée. La colonne Goose est le runtime C statique, 240,128 octets. Le Tableau 5 est le score de 10 secondes avec le runtime Visual C partagé. Le Tableau 6 n'a pas reçu une nouvelle horloge pour la première image.

| | C++ | Rust | Goose |
|---|---:|---:|---:|
| Première image, lancement 1, ms | 185.3 | **172.6** | 199.3 |
| Première image, lancement 2, ms | **144.3** | 155.4 | 144.5 |
| Première image, lancement 3, ms | **144.6** | 150.2 | 148.9 |
| Médiane de la première image, ms | **144.6** | 155.4 | 148.9 |

## 4. Mode jeu WASM sur PC

Les trois programmes ont été compilés de nouveau, cette fois vers WebAssembly, et ont tourné dans Chrome l'un après l'autre. Chaque programme passe son temps à écrire les matrices de rotation des cubes. Une plateforme C partagée crée le contexte WebGL2, le maillage, la caméra et les shaders. Les langages ne diffèrent que par ce travail sur les matrices et par le runtime que chaque compilateur apporte. La boucle est un main bloquant, pas un rappel cadencé par le rafraîchissement, donc le rafraîchissement du moniteur ne plafonne pas les trois programmes au même rythme. AVX n'existe pas sur cette cible. Chaque langage reçoit du SIMD 128 bits. Cela retire l'avantage qu'avait le chemin AVX2 de MSVC dans l'exécution native, ce qui est la comparaison équitable pour un navigateur de téléphone : un téléphone compilerait ce WASM, pas le binaire Windows natif.

Chrome a rapporté le renderer comme ANGLE sur la NVIDIA GeForce RTX 5080, Direct3D 11, dans chaque journal. Les matrices CHECK correspondent entre les trois langages à huit décimales, y compris la translation de grille 64 de -39.375, et l'erreur GL est 0. Deux choses que le tableau natif a, ce navigateur ne les a pas. Chrome sur cette machine n'expose pas le compteur GPU disjoint (disjoint timer), donc le temps GPU par frame est absent et les journaux impriment 0. WebGL2 ne fournit pas le compteur d'échantillons d'occlusion. Le chiffre de CPU du processus imprimé par la page est 100 pour cent dans chaque langage, parce que l'horloge Emscripten suit l'onglet et que la boucle ne dort jamais. Il n'est pas comparable aux 126 à 127 pour cent d'un cœur du natif dans le Tableau 5. L'utilisation et la puissance GPU ci-dessous viennent d'échantillons nvidia-smi pris pendant que le GPU était à 15 pour cent ou au-dessus, ce qui écarte les échantillons du lancement de Chrome et l'échantillon après la fermeture de la fenêtre.

**Figure 3.** Le jeu WASM dans Chrome, après que les cubes étaient à l'écran. Module C++, WebGL2, RTX 5080 matériel à travers ANGLE. Les lignes sous la grille sont le journal propre de la page à cet instant.

![Figure 3. Le jeu WASM dans Chrome.](figures/figure-3-wasm.png)

**Tableau 8.** Première passe WASM, 10:54. Goose mène d'environ 1.2 pour cent sur Rust et d'environ 3 pour cent sur C++.

| Langage | FPS | Frames | Mise à jour CPU, ms | Frame CPU, ms | Utilisation GPU | Puissance GPU | Pixel central |
|---|---:|---:|---:|---:|---:|---:|---|
| C++ | 93.40 | 934 | 10.690 | 10.706 | 23.2% | 49.8 W | 162, 71, 28 |
| Rust | 95.32 | 954 | 10.477 | 10.491 | 23.4% | 50.4 W | 161, 71, 28 |
| Goose | **96.46** | 965 | 10.353 | 10.367 | 23.3% | 49.3 W | 161, 71, 28 |

**Tableau 9.** Deuxième passe WASM, 11:03, observée à l'écran. Rust mène. Goose et Rust ont échangé leurs places à l'intérieur d'une bande d'environ deux pour cent. C++ reste à 93.3 fps.

| Langage | FPS | Frames | Mise à jour CPU, ms | Frame CPU, ms | Utilisation GPU | Puissance GPU | Pixel central |
|---|---:|---:|---:|---:|---:|---:|---|
| C++ | 93.29 | 933 | 10.703 | 10.719 | 22.7% | 49.8 W | 160, 70, 27 |
| Rust | **95.26** | 953 | 10.482 | 10.497 | 24.0% | 49.3 W | 161, 71, 27 |
| Goose | 94.36 | 944 | 10.581 | 10.598 | 23.7% | 49.2 W | 160, 70, 27 |

Une frame prend 10.4 à 10.7 ms, et c'est le même temps que celui passé sur le CPU. Sur ce PC, la carte graphique finit de dessiner pendant que le programme écrit encore les matrices des cubes, donc la carte n'est pas la partie lente. La carte graphique était occupée à environ 23 pour cent, et elle a tiré environ 50 W pour les trois, contre environ 2.29 ms, 60 à 64 pour cent, et environ 76 W dans l'exécution native du Tableau 5. Écrire les matrices ici est environ 2.2 à 2.4 fois plus lent que ce même travail dans le jeu natif. Le changement de rang par rapport à l'exécution native est le changement de compilateur : un seul clang, la même largeur SIMD, et le chemin AVX2 de MSVC a disparu. Une avance d'un pour cent qui s'inverse quand le test est répété est une égalité pour ce FPS (images par seconde) sur ce PC. Les lignes téléphone du Tableau 14 sont un résultat séparé.

Le Tableau 10 est l'autre moitié de ce banc d'essai navigateur : le téléchargement compressé, et le temps depuis le début du chargement de la page jusqu'à la première frame. Les modules sont les fichiers notés. Ils n'ont pas été reconstruits pour cette horloge, et les journaux de 10:54 et de 11:03 n'ont pas été réécrits. Chacun des trois lancements a utilisé un profil Chrome neuf, donc la compilation était à froid, sur la grille de 64 au cube. L'horloge est l'origine temporelle de la page, lue au premier dessin des cubes et au flush qui les présente. Le transfert localhost, entre 4 et 18 ms, est soustrait, donc la colonne mesurée de première frame a un temps de téléchargement de zéro. Cette colonne est la compilation, la préparation WebGL et la première écriture des matrices sur ce PC. Les médianes sont 428.5 ms, 407.3 ms et 464.3 ms. Rust arrive un peu plus tôt à la frame locale. Les trois lancements d'un langage bougent de plus que l'écart entre C++ et Rust.

Le téléchargement téléphone est calculé, parce que ce transfert localhost a été retiré. Le débit est le profil 4G de WebPageTest, 9 Mbit/s descendants, la même liaison descendante nominale que Chrome DevTools appelle Fast 4G. Le temps de transfert utilise Brotli, la compression qu'un navigateur demande avant gzip. Brotli change la taille du téléchargement et ne change pas le FPS (images par seconde) après que le module est compilé. Le téléchargement Brotli est le module WebAssembly plus le fichier JavaScript, fois huit, divisée par 9,000,000, puis arrondie à la milliseconde la plus proche. Le même profil nomme aussi un aller-retour de 170 ms. Cette attente a la même longueur pour les trois, donc elle n'est pas dans la somme. Les sommes sont 454.5 ms pour C++, 475.3 ms pour Rust et 511.3 ms pour Goose. C++ mène cette somme de 20.8 ms. Les trois lancements à froid de chaque langage couvrent déjà plus que cela, donc un démarrage peut tomber dans l'autre sens. L'ordre des tailles de fichiers ne bouge pas.

**Tableau 10.** Taille WASM compressée, téléchargement 4G calculé, et temps jusqu'à la première frame. Le téléchargement est le module WebAssembly plus le fichier JavaScript qui le charge. Le téléchargement mesuré a été retiré, donc la ligne 4G remplace un zéro. La plus basse valeur de chaque ligne est marquée. Le FPS (images par seconde) reste dans le Tableau 8 et le Tableau 9.

| | C++ | Rust | Goose |
|---|---:|---:|---:|
| Fichiers gzip, octets | **32,942** | 87,289 | 57,881 |
| Fichiers Brotli, octets | **29,480** | 76,580 | 52,317 |
| Téléchargement 4G, 9 Mbit/s, ms | **26** | 68 | 47 |
| Première frame, lancement 1, ms | 430.6 | **423.4** | 464.3 |
| Première frame, lancement 2, ms | **368.0** | 407.3 | 456.7 |
| Première frame, lancement 3, ms | 428.5 | **380.1** | 527.5 |
| Médiane de la première frame, ms | 428.5 | **407.3** | 464.3 |
| Médiane plus 4G, ms | **454.5** | 475.3 | 511.3 |

## 5. Tailles des données

Il y a deux tailles de données à expliquer. L'une est la quantité de RAM que la base de données utilise pendant qu'elle tourne. L'autre est la taille des fichiers que l'on livre : le téléchargement du navigateur, et le programme du jeu natif sur le disque. La mémoire de pic, à la section 2, est la quantité de RAM que la base de données occupe pendant qu'elle travaille. Sur la passe observée, ce pic de RAM est 247.5 MB pour Goose, 600.1 MB pour C++ et 694.1 MB pour Rust. Les tailles de cette section sont ce qu'un navigateur télécharge avant que le jeu WASM tourne, et ce que pèse l'exécutable du jeu natif une fois que les trois partagent le runtime Visual C. Le Tableau 4 et le Tableau 7 sont des horloges de lancement sur ce PC, sans téléchargement ajouté. Pour un jeu navigateur, le joueur ressent ce téléchargement compressé directement, comme une partie de l'attente avant la première frame dans le Tableau 10. Les navigateurs demandent Brotli d'abord et se replient sur gzip. Le Tableau 11 est les fichiers de jeu construits, compressés comme un hôte statique les livre : gzip au niveau 9, et Brotli à la qualité 11. Le joueur attend ensemble le module WebAssembly et le fichier JavaScript qui le charge. La compression ne change pas le FPS (images par seconde) après que le module a été compilé. Les fichiers du Tableau 6 sont une liaison différente, 171,008, 290,304 et 236,032 octets, parce que le runtime C se trouve à l'intérieur de l'exécutable. Ils ne sont pas ce tableau.

**Tableau 11.** Octets sur disque pour le jeu. La colonne exécutable est le programme de cubes sur PC qui charge le runtime Visual C partagé, pas la base de données, pas la liaison Goose statique, et pas les fichiers du Tableau 6. Le plus petit exécutable de jeu et le plus petit téléchargement Brotli sont marqués. Tous les chiffres sont des tailles de fichiers mesurées.

| Langage | Exécutable du jeu | Module WASM | Fichier JS | WASM + JS brut | gzip | Brotli |
|---|---:|---:|---:|---:|---:|---:|
| C++ | **27,136** | 46,990 | 30,021 | 77,011 | 32,942 | **29,480** |
| Rust | 139,776 | 130,783 | 74,339 | 205,122 | 87,289 | 76,580 |
| Goose | 57,344 | 67,977 | 75,796 | 143,773 | 57,881 | 52,317 |

D'habitude, WebAssembly se compresse à environ 44 à 48 pour cent de sa taille brute. Le fichier JavaScript qui charge ce module est du texte répétitif, donc il se compresse davantage, à environ 26 à 28 pour cent de sa taille brute. C++ est le plus petit fichier de jeu qu'un joueur ou un installateur voit : 27,136 octets natifs, et 29,480 octets pour le téléchargement Brotli. Le jeu Goose qui charge ce runtime partagé fait 57,344 octets. Le module WebAssembly de Goose est plus petit que celui de Rust, 67,977 octets contre 130,783, parce que le module Rust porte davantage de sa bibliothèque standard. Ensemble, le téléchargement Brotli de Goose fait 52,317 octets et celui de Rust 76,580. Le téléchargement C++ fait 56 pour cent du téléchargement Goose et 38 pour cent du téléchargement Rust.

**Tableau 12.** Le transfert 4G, montré comme une arithmétique. Octets fois huit, divisés par 9,000,000 bit/s. WebPageTest étiquette cette liaison descendante 4G. Arrondi à la milliseconde la plus proche. Ce n'était pas un téléchargement chronométré. La ligne arrondie est la ligne 4G du Tableau 10.

| | C++ | Rust | Goose |
|---|---:|---:|---:|
| Fichiers Brotli, octets | 29,480 | 76,580 | 52,317 |
| Fois huit, bits | 235,840 | 612,640 | 418,536 |
| À 9,000,000 bit/s, ms | 26.2 | 68.1 | 46.5 |
| Arrondi à 1 ms | **26** | 68 | 47 |

À 9 Mbit/s, l'écart entre le plus petit et le plus grand de ces trois téléchargements de code est 42 ms. C'est réel, et c'est aussi petit à côté d'un paquet de textures, d'une bande sonore ou d'un cache de shaders. Pour ce test de cubes, le langage ne raccourcit pas une attente qu'un joueur peut sentir une fois que l'art est gros. Pour un petit jouet web sans paquet d'assets, la colonne du code est l'attente, et le Tableau 10 ajoute par-dessus la compilation sur ce PC et la première écriture des matrices. Un outil de longue durée se soucie du pic de RAM à la section 2. Un joueur qui attend de commencer une partie se soucie du Tableau 10 et du Tableau 11.

## 6. Mode jeu WASM sur téléphone

Le téléphone et ce PC ne répondent pas à la même question. Sur ce PC, WebAssembly se juge par le temps d'attente avant que le jeu commence. Sur un téléphone, il se juge par le FPS (images par seconde) sur la grille de l'étude, qui est la grille 64.

Les Tableaux 8 et 9 sont le WebAssembly sur ce PC, sur la RTX 5080. Ces exécutions ont atteint 93 à 96 images par seconde, et la carte graphique a utilisé environ 50 W. Un téléphone n'a pas cette carte, donc ces chiffres ne sont pas des résultats de téléphone. Le Tableau 10 est ce temps Chrome sur ce PC plus un téléchargement 4G calculé. Les trois mêmes fichiers ont la même taille sur un téléphone : à 9 Mbit/s, le temps 4G ne change pas. Huit téléphones ont ensuite exécuté la même scène, une passe chacun, le 18 décembre 2026. L'affichage est encore 1280 par 720. Le Tableau 14 a deux sections. La grille 16 dure 4 secondes et dessine 49,152 triangles. La grille 64 dure 10 secondes, dessine 3,145,728 triangles, et c'est la grille de cette étude. Le Tableau 15 est la taille du téléchargement et le temps jusqu'à la première frame. Ces trois fichiers sont les mêmes sur chaque téléphone, donc ils ne sont pas des colonnes en plus dans le Tableau 14.

**Figure 4.** La page téléphone, montrée sur le LG Wing : le menu, le rapport téléphone, et une exécution pendant que les cubes se dessinent.

![Figure 4. La page téléphone sur le LG Wing.](figures/figure-4-phone.png)

**Tableau 14.** Banc d'essai de huit téléphones. La section grille 16 est 4 secondes et 49,152 triangles. La section grille 64 est 10 secondes, 3,145,728 triangles, et c'est la grille de l'étude. Le FPS (images par seconde) le plus haut de chaque ligne est marquée, sauf la cellule Rust grille 16 du A55, qui est imprimée mais non marquée. L'affichage est 1280 par 720. gpu_ms est 0 sur chaque ligne. L'iPhone 16e et l'iPhone XR ont utilisé Safari. L'iPhone 15 a utilisé Chrome. L'iPhone 17 Pro a utilisé Edge. Chaque téléphone Android a utilisé Chrome. Chrome rapporte ces téléphones comme Android 10, donc la chaîne GPU est l'identité. Le journal du LG Wing est la page plus ancienne : il enregistre gl_error 1280. Les sept autres ont rejeté le compteur GPU (timer) puis ont enregistré gl_error 0.

| Téléphone | Navigateur | GPU | Grille | Triangles | C++ | Rust | Goose |
|---|---|---|---:|---:|---:|---:|---:|
| iPhone 17 Pro | Edge | Apple GPU | 16 | 49,152 | 6339.00 | **6973.25** | 6473.75 |
| iPhone 16e | Safari | Apple GPU | 16 | 49,152 | 6371.50 | **6817.30** | 6496.25 |
| iPhone 15 | Chrome | Apple GPU | 16 | 49,152 | 5609.75 | **5775.25** | 4984.00 |
| Samsung S26 Ultra | Chrome | Adreno 840 | 16 | 49,152 | **7292.32** | 6648.08 | 6079.50 |
| iPhone XR | Safari | Apple GPU | 16 | 49,152 | 2403.25 | **2491.25** | 2477.88 |
| Galaxy S23 FE | Chrome | Adreno 730 | 16 | 49,152 | **1800.82** | 1771.82 | 1702.57 |
| Galaxy A55 | Chrome | Xclipse 530 | 16 | 49,152 | 2046.40 | 1246.76 | 2199.20 |
| LG Wing | Chrome | Adreno 620 | 16 | 49,152 | **465.70** | 461.79 | 443.72 |
| iPhone 17 Pro | Edge | Apple GPU | 64 | 3,145,728 | 97.23 | **106.77** | 75.53 |
| iPhone 16e | Safari | Apple GPU | 64 | 3,145,728 | 91.00 | **96.07** | 74.70 |
| iPhone 15 | Chrome | Apple GPU | 64 | 3,145,728 | 74.19 | **76.24** | 65.51 |
| Samsung S26 Ultra | Chrome | Adreno 840 | 64 | 3,145,728 | 61.21 | **63.90** | 60.04 |
| iPhone XR | Safari | Apple GPU | 64 | 3,145,728 | 35.99 | **37.04** | 31.05 |
| Galaxy S23 FE | Chrome | Adreno 730 | 64 | 3,145,728 | **31.42** | 30.82 | 29.90 |
| Galaxy A55 | Chrome | Xclipse 530 | 64 | 3,145,728 | 25.25 | **26.62** | 25.03 |
| LG Wing | Chrome | Adreno 620 | 64 | 3,145,728 | 13.69 | **13.98** | 13.68 |

**Tableau 15.** Ce tableau compare la taille du téléchargement et le temps jusqu'à la première frame pour chaque langage. Le téléchargement Brotli est le module WebAssembly plus le fichier JavaScript qui le charge. C'est le fichier qu'un navigateur demande avant gzip. La colonne 4G est ce téléchargement à 9 Mbit/s, le même calcul que le Tableau 10, pas un téléchargement chronométré sur un téléphone. La première frame est la médiane sur ce PC tirée du Tableau 10. Les téléphones n'ont pas chronométré de première frame. La plus basse valeur de chaque colonne est marquée.

| Langage | Fichiers Brotli, octets | Téléchargement 4G, ms | Première frame sur ce PC, ms | Première frame plus 4G, ms |
|---|---:|---:|---:|---:|
| C++ | **29,480** | **26** | 428.5 | **454.5** |
| Rust | 76,580 | 68 | **407.3** | 475.3 |
| Goose | 52,317 | 47 | 464.3 | 511.3 |

C++ a le plus petit téléchargement : le module WebAssembly et le fichier JavaScript qui le charge, compressés ensemble. C'est aussi le plus court transfert 4G calculé. Rust montre la première image plus tôt quand on laisse ce téléchargement de côté. Ajoutez le transfert 4G et C++ est en avance de 20.8 ms. Un lancement à froid varie déjà de plus de 20.8 ms, donc un autre démarrage peut tomber dans l'autre sens.

Sur les lignes de grille 64, l'iPhone 17 Pro et l'iPhone 16e gardent C++ et Rust près de la fréquence WebAssembly sur ce PC, et Goose tombe à environ 75 fps. L'écriture des matrices reste près de 13 à 15 ms pendant que les deux autres tombent à environ 9 à 11 ms. Sur le S26 Ultra, le S23 FE, le A55 et le Wing, la frame entière est plus longue et les trois langages se tiennent proches. L'écriture des matrices sur le Wing en grille 64 prend environ 73 ms, contre environ 10.5 ms pour ce même travail sur ce PC. Goose est le plus lent des trois sur chaque ligne de grille 64. Une passe grille 64 antérieure sur le Wing avait C++ légèrement devant Rust, 13.65 fps contre 13.60, donc l'avance de deux pour cent de ce téléphone n'est pas stable. Sur la grille 16, le pixel central est 208, 92, 36, sauf la ligne C++ du Wing, qui est 209, 92, 36, et le A55, qui est 208, 91, 36. Sur l'A55, la cellule Rust de la grille 16 imprime 1,246.76 images par seconde, mais 8,860 frames en 4.0004 secondes ne font pas ce nombre, donc cette cellule n'est pas marquée. Sa ligne de grille 64 est cohérente.

Une application téléphone native, compilée pour ARM et liée à l'API graphique propre du téléphone, n'a pas été construite et n'a pas été exécutée. Le Tableau 14 est le FPS (images par seconde) sur téléphone. Le Tableau 15 est le téléchargement et la première frame sur ce PC. Les lignes de FPS (images par seconde) ne remplacent pas ce téléchargement. Le Tableau 4 et le Tableau 7 sont des lancements Windows. Le Tableau 6 est la passe Windows où chaque langage écrit son propre sinus.

## 7. Gagnant par produit

Il y a un langage de programmation gagnant pour chaque usage. Pour une base de données, la question est de savoir si elle tient en mémoire. Pour un jeu 3D sur PC, la question est de savoir si la cadence reste stable. Pour une page web sur ce PC, la question est de savoir si elle démarre avant que le joueur parte. Pour la même page sur un téléphone, la question est de savoir si la cadence reste stable.

**Tableau 13.** Un gagnant par produit. Les lignes sur PC ont été mesurées sur cet ordinateur. La ligne téléphone est la section 6. Ce n'est pas une affirmation que les deux autres ne peuvent pas livrer. La ligne native est le Tableau 5.

| Produit que l'on utilise | Ce dont ce marché a besoin | Ce qui a été mesuré | Gagnant |
|---|---|---|---|
| Application monothread. Outils, compilateurs, pipelines de contenu et services dont le temps est des données à taille variable sur un seul cœur. | Débit et RAM. Quelqu'un fait tourner le programme pendant des minutes ou des heures. Moins de mémoire et une exécution plus courte font gagner du temps. | Base de données observée : Goose 509.881 ms et 247.5 MB, Rust 967.750 ms et 694.1 MB, C++ 1,033.687 ms et 600.1 MB. Même somme de contrôle. La passe de 11:36 a classé de la même façon. Le temps jusqu'à main, Tableau 4, est d'environ 10 à 13 ms et ne comble pas cet écart. | <img src="figures/win-goose.png" alt="Goose" width="88"> |
| Jeu 3D natif. Un titre pour PC ou pour console avec sa propre fenêtre, un thread de rendu et un pipeline d'assets. Les threads et un rappel du système d'exploitation font partie du produit. | Un temps de frame tenu, un pilote et un moteur que l'industrie sait déjà doter en personnel, et un binaire qui se perd dans le bruit à côté des assets. | Les trois chargent le runtime Visual C partagé. C++ exécute la frame à 219.3 fps contre 211.6 pour Goose et 209.1 pour Rust. Le GPU est à égalité à 2.29 ms. Les exécutables font 27 KB, 57 KB et 140 KB. Le fichier Goose statique, 240 KB, n'est pas ce score. Le Tableau 6, où le sinus est écrit dans le programme, est une question différente et n'est pas cette attribution. | <img src="figures/win-cpp.png" alt="C++" width="88"> |
| Jeu WASM sur PC. Le même programme dans Chrome sur ce PC. Le code arrive en WebAssembly, et l'attente avant de jouer fait partie du produit. | Temps jusqu'à la première frame sur ce PC. L'art domine le téléchargement d'un vrai jeu. Un langage gagne encore sur la taille du code. | Sur ce PC le FPS (images par seconde) est une égalité : environ 93 fps pour C++ et 94 à 96 fps pour Rust et Goose. Téléchargement Brotli 29.5 KB pour C++, 76.6 KB pour Rust et 52.3 KB pour Goose. Temps médian jusqu'à la première frame sur ce PC, transfert localhost retiré : 428.5 ms, 407.3 ms, 464.3 ms. Plus un transfert 4G calculé à 9 Mbit/s : 454.5 ms, 475.3 ms, 511.3 ms. L'avance de 20.8 ms est à l'intérieur de la dispersion des lancements à froid. Le Tableau 15 est cette ligne. | <img src="figures/win-cpp.png" alt="C++" width="88"> |
| Jeu WASM sur téléphone. La même scène dans un navigateur de téléphone. | Un FPS (images par seconde) tenu sur la grille de l'étude. Les modules sont les fichiers sur PC. Cette ligne ne chronomètre ni un téléchargement sur téléphone ni une première frame sur téléphone. | Tableau 14, grille 64, une passe, 3,145,728 triangles. Rust mène sur sept téléphones. Sur l'iPhone 17 Pro et l'iPhone 16e, Rust est à 106.77 et 96.07 fps et Goose tombe à environ 75. Sur le Galaxy S23 FE, C++ est à 31.42 et Rust à 30.82. Sur les téléphones plus lents les trois restent proches. Goose est dernier sur chaque ligne de grille 64. La grille 16 est un contrôle plus court et n'est pas cette attribution. Aucun téléphone n'a renvoyé de temps GPU. | <img src="figures/win-rust.png" alt="Rust" width="88"> |

Goose est le gagnant pour une nouvelle application monothread dont le temps va dans des enregistrements à taille variable et des dictionnaires, ce qu'est cette base de données. Sur la passe observée, il a fini en 510 ms et 247.5 MB. Rust a pris 968 ms et 694 MB. C++ a pris 1,034 ms et 600 MB. La passe antérieure a classé de la même façon. La marge est assez grande pour que le mouvement entre les deux passes ne change pas l'attribution. Le programme C++ réserve déjà son stockage et garde les noms courts à l'intérieur de l'objet string, donc cet écart est contre cette bibliothèque, sur ce seul programme. Un hôte de plugins, un pool de threads ou une procédure de fenêtre se trouve hors de l'attribution. Goose n'a pas de pointeurs de fonction et pas de mémoire partagée. Rust et C++ couvrent ce marché. Rust est le plus proche des deux quand cette base de données est la charge de travail et que la sûreté mémoire est une exigence. C++ est le plus proche quand le programme doit absorber une base de code C++ existante. Le Tableau 4 est le temps jusqu'à main, environ 10 à 13 ms sur un démarrage à chaud. Cela ne change pas l'attribution. Rust reste le plus petit binaire d'application, dans le Tableau 2.

C++ est le gagnant pour un jeu natif qui appelle la bibliothèque mathématique de la plateforme. Sur la passe où les trois chargent VCRUNTIME140.dll, il a gagné la frame que cette étude utilise pour l'attribution, et il a produit le plus petit exécutable de jeu. La marge de C++ à Rust est d'environ cinq pour cent, ce qui ne décidera pas à lui seul d'un jeu amusant. Goose se situe entre les deux, à 211.6 fps et 57 KB. Rust est l'alternative quand l'équipe veut la sûreté mémoire et acceptera une écriture des matrices un peu plus lente et un binaire de 140 KB. Un titre 3D livré comprend encore la fenêtre, les threads et le pilote graphique. Dans cette étude, la fenêtre et les threads sont écrits en C, et la frame chronométrée favorise C++. Le résultat de la base de données ne déplace pas cette attribution, parce qu'une frame n'est pas une base de données. Le temps du matin jusqu'à la première image est proche entre les trois langages, avec des médianes à chaud de 144.6 ms, 155.4 ms et 148.9 ms. Le fichier Goose de ce lancement était le runtime statique.

Le Tableau 6 répond à une autre question, et il ne déplace pas l'attribution ci-dessus. Avec le sinus écrit dans le programme, et sans import de VCRUNTIME140.dll, Rust exécute la frame à 336.54 fps, C++ à 250.23, et Goose à 86.65. Rust a fini d'écrire les matrices plus vite que la carte graphique a fini de dessiner. C++ reste le plus petit de ces trois fichiers, à 171,008 octets contre 236,032 et 290,304. Une équipe qui livre avec la bibliothèque mathématique de la plateforme devrait partir du Tableau 5. Une équipe qui voulait que la comparaison soit l'arithmétique propre du langage, plutôt qu'un appel dans la bibliothèque C partagée, devrait lire le Tableau 6. Dans cette lecture, Rust mène la frame, et Goose devrait garder l'appel de bibliothèque, parce que le Tableau 5 est le Goose le plus rapide.

C++ est le gagnant pour un jeu WASM sur PC, sur le critère mesuré sur ce PC : l'attente avant de jouer. Sur ce PC, le FPS (images par seconde) ne sépare pas les langages une fois qu'ils partagent un compilateur et une largeur SIMD. Rust atteint la première frame locale un peu plus tôt. Le téléchargement mesuré a été retiré, donc l'attente téléphone ajoute un transfert 4G à 9 Mbit/s. Cette somme est 454.5 ms pour C++, 475.3 ms pour Rust et 511.3 ms pour Goose. C++ mène de 20.8 ms, ce qui se situe à l'intérieur de la dispersion des trois lancements à froid. Le Tableau 15 est cette taille, ce temps 4G, et la première frame de ce PC. Le FPS (images par seconde) sur téléphone ne remplace pas cette somme. La base de données de la section 2 n'a pas été mesurée sous WebAssembly, et cette attribution ne couvre pas un jeu web dont le temps CPU est ce genre de travail. Les assets d'un vrai jeu devraient être compressés en Brotli dans un cas comme dans l'autre. Eux, et non ces modules, fixeront l'attente quand l'art est gros. Pour un petit jeu web sur ce PC, un langage gagne encore sur la taille du code, et ce langage est C++.

Rust est le gagnant pour le jeu WASM sur téléphone sur la grille de l'étude. Le Tableau 14, section grille 64, est cette mesure. Rust mène sur sept des huit téléphones. L'écart est grand sur l'iPhone 17 Pro et l'iPhone 16e, où Goose tombe à environ 75 fps. Sur le Galaxy S23 FE, C++ mène d'une petite marge, 31.42 fps contre 30.82, et sur les téléphones plus lents les trois restent proches. Goose est dernier sur chaque ligne de grille 64. La grille 16 est une autre charge de travail et n'est pas cette attribution. Aucun téléphone n'a renvoyé de temps GPU, et aucun téléphone n'a chronométré de première frame. Le téléchargement du Tableau 15, ce sont les fichiers sur PC, donc il ne désigne pas le gagnant téléphone. Decoy3D est mon application Windows, et elle peut exporter un jeu WASM. Cette ligne téléphone convient pour essayer Rust pour ce jeu exporté. Le Tableau 6 est une passe Windows à mathématique propre et ne se transpose pas à WebAssembly. Le Tableau 5 favorise encore C++ sur la frame native à runtime égal, d'environ cinq pour cent, et Decoy3D est une base de code C++ existante, donc ces résultats ne donnent pas une raison suffisante de modifier le moteur 3D vers un autre langage.

Goose est un nouveau langage. Ces scores sont Goose v2026.6, mesurés le 18 décembre 2026. Je pourrais lancer une autre série de ces tests à l'avenir et comparer comment la performance évolue.

## 8. Sources et comment refaire les mesures (Appendice)

La ligne des auteurs citée plus haut est celle publiée avec le dépôt Goose. Goose ici est v2026.6, runtime 7dae532b125a. Le compilateur C++ de la base de données est 19.42.34436. rustc est 1.100.0. Les sources sont un seul dépôt. Les chemins ci-dessous sont des répertoires à l'intérieur.

Base de données : `app/cpp`, `app/rust` et `app/goose`. L'exécutable prend le nombre d'ordres. Aucun argument signifie 200,000 ordres, un contrôle court, et cette exécution ne correspondra pas aux tableaux. Les deux passes de la section 2 ont été démarrées avec 2,000,000, deux échauffements, puis trois exécutions mesurées, C++ puis Rust puis Goose, avec quatre secondes entre les langages. La fenêtre de console observée est la passe de 11:40. La passe de 11:36 a utilisé le même protocole. La Figure 1 est une exécution unique plus tardive des mêmes trois programmes, gardée comme capture du test.

Jeu natif : `game/cpp`, `game/rust` et `game/goose`. L'exécutable prend une grille facultative et une durée de mesure en secondes. Aucun argument signifie 64 cubes de côté, 262,144 cubes, pendant 10 secondes. La Figure 2 est la fenêtre C++ pendant que cette grille est à l'écran. Le Tableau 5 est la passe de l'après-midi, grille 64 et 10 secondes, C++ puis Rust puis Goose. C++ et Rust sont les exécutables release, 27,136 et 139,776 octets, qui importent tous les deux VCRUNTIME140.dll. Goose pour cette passe était le main.c généré, goose_runtime.c et platform.c, compilés avec `cl /O2 /MD`. platform.c a aussi reçu `/Oi /Ot /arch:AVX2`. La liaison était opengl32, user32 et gdi32, et le fichier fait 57,344 octets et importe VCRUNTIME140.dll. Le fichier Goose statique du matin est resté sur la machine de mesure et n'est pas dans ce dépôt. Ce fichier faisait 240,128 octets. Le Tableau 7 a utilisé une construction du matin plus tardive qui a imprimé une fois après le premier SwapBuffers, lancée en grille 64 et 1 seconde de mesure. Ce print a été retiré ensuite, et l'exécutable statique noté a été restauré.

Le Tableau 6 est une passe plus tardive le même après-midi. Le sinus et le cosinus sont le polynôme de Cephes de la section 3, derrière `/DOWN_MATH` dans le fichier C++, la fonctionnalité Cargo `ownmath` dans le fichier Rust, et `main_ownmath.goose`. C++ était `cl /MT /O2 /Oi /Ot /GL /arch:AVX2 /fp:precise /std:c++20` avec l'optimisation à l'édition de liens, écrit à côté de l'arbre de construction afin que `build/Release/cube_bench.exe` reste à 27,136 octets. Rust a utilisé `RUSTFLAGS` `target-cpu=native` et `target-feature=+crt-static`, avec le répertoire target placé hors du dépôt, afin que `target/release/cube_bench.exe` reste à 139,776 octets. Goose était `goose build -o` de `main_ownmath.goose`, donc `cube_bench.exe` est resté à 240,128 octets. Les trois fichiers du Tableau 6 n'importent pas VCRUNTIME140.dll. L'ordre était C++ puis Rust puis Goose, grille 64, 10 secondes, quatre secondes entre les langages. Le balayage d'erreur était un programme C séparé, `/O2 /fp:precise`, par pas de 0.0001 de -40 à 40 contre sinf et cosf.

WASM : `wasm`. `build.bat` écrit les trois modules. `node run.js cpp rust goose`, avec `GRID` et `SEC` définis, ouvre un profil Chrome neuf par langage et écrit `build/cpp.log`, `build/rust.log` et `build/goose.log`. La section 4 est la passe de 10:54 et la passe observée de 11:03. Les tailles compressées sont le gzip de niveau 9 et le Brotli de qualité 11 de ces fichiers. La Figure 3 est la page Chrome après que les cubes se dessinaient, et la ligne de renderer dans la capture nomme la RTX 5080. Le Tableau 10 a servi ces mêmes modules depuis 127.0.0.1 sur un port privé, avec l'horloge de première frame dans la page, et a écrit son journal hors du répertoire de construction. Les trois journaux officiels sont encore la passe de 11:03. La colonne 4G est le téléchargement Brotli fois huit, divisée par 9,000,000. Ce n'était pas un téléchargement chronométré. Le Tableau 14 est `wasm/Some phone test results`, une passe grille 16 et une passe grille 64 de chaque bouton. Le fichier du LG Wing est la page plus ancienne. Les sept autres ont rejeté le compteur GPU (timer) puis ont enregistré gl_error 0. La Figure 4 est cette page. Le Tableau 15 répète la paire Brotli du Tableau 10, le temps 4G calculé et la médiane de première frame sur ce PC.

Les cellules ombrées sont la meilleure valeur de cette ligne ou, dans les tableaux de jeu, la meilleure valeur nommée dans la légende. Deux passes d'application, une exécution du jeu 3D sur PC avec le runtime Visual C partagé, une exécution de jeu natif à mathématique propre, et deux exécutions WASM sur PC montrent le classement sur PC. La catégorie téléphone est une passe sur huit téléphones. Ce ne sont pas une étude de variance sur plusieurs jours. Les tableaux de lancement ajoutent trois démarrages chacun. Les quatre figures illustrent les tests. Les scores restent dans les tableaux.
