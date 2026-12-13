# Session de test n°1 (Phase 0)

Prérequis : éditeur ouvert APRES `RebuildAndOpen.bat` (sinon le code Parkour n'est pas permanent).
Lancer `Lvl_RuinedCity` > Play. Console : touche ² ou ~.

## 0. Vérifications d'entrée (1 min)
- [ ] Le HUD s'affiche (score en haut à gauche, objectif en bas).
- [ ] `BP_PlatformingCharacter` contient : ParkourScore, ParkourSlideVault, ParkourWallRun, ParkourSlide (+ LedgeGrab désactivé).
- [ ] Aucun message rouge dans l'Output Log au lancement.

## 1. Score et gates
- [ ] Flip (E), backflip (Q), spin (R) en l'air : points + multiplicateur dans le HUD.
- [ ] Le combo est banké dès que le joueur touche le sol ; un flip non terminé à l'atterrissage = BAIL.
- [ ] `Parkour.AddScore 4000` : Gate 1 (x=-200) s'enfonce, bannière « ZONE UNLOCKED ».
- [ ] `Parkour.AddScore 12000` : Gate 2 (y=400) s'ouvre.
- [ ] Les panneaux « LOCKED » des gates sont lisibles des deux côtés (orientation à vérifier).
- [ ] `Parkour.Reset` remet tout à zéro.

## 2. Mouvements (noter le ressenti, pas seulement « ça marche »)
Slide vault : blocs bas de la plaza (y=-1500), étals du marché.
- [ ] Déclenchement fiable, pas de blocage devant un bloc, vitesse conservée à la sortie.
Wall run : murs de la plaza (y=-2800 / x=-1000), rues du marché.
- [ ] Prise du mur à gauche ET à droite ; saut hors du mur ; chute si obstacle devant.
Slide au sol (CTRL) : courir puis maintenir CTRL.
- [ ] Transition progressive, vitesse conservée, légère décélération, relevé sans à-coup.
- [ ] Pas de patinage debout après la slide (relâcher puis ne pas pousser de direction).
- [ ] Descente de rampe (accélère), sous un obstacle bas (reste baissé).
- [ ] CTRL maintenu juste avant l'atterrissage = slide à l'impact.
Enchaînements : slide > saut > flip > wall run > atterrissage : aucun mouvement ne doit en bloquer un autre.

## 3. Points de vigilance connus (hypothèses à confirmer)
1. Espace pendant un wall run : le saut du template (double/wall jump) peut se cumuler avec mon saut hors du mur.
2. Poses faites en code (slide, vault, wall run) : aspect raide, à juger visuellement.
3. Wall run : la détection demande 3 impacts (bas/milieu/haut) ; murs très fins ou coins peuvent la rater.
4. Matériaux M_City_Pattern : vérifier échelle des briques, couleurs, absence d'étirement.
5. Premier lancement : compilation des shaders (lent) normale.
6. Fenêtres/auvents sans collision : ne doivent pas gêner le wall run.

## 4. Rapport
Pour chaque point : OK / bug / « pas agréable » + une phrase. Capture si c'est visuel.
