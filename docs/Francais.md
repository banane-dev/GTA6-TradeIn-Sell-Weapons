# TradeIn · Revendre ses armes dans GTA VI

[**Télécharger la v1.0.1 (ZIP)**](https://github.com/banane-dev/GTA6-TradeIn-Sell-Weapons/releases/download/v1.0.1/TradeIn-1.0.1-VODKA.zip) · [ASI seule](https://github.com/banane-dev/GTA6-TradeIn-Sell-Weapons/releases/download/v1.0.1/TradeIn.asi) · [TradeIn.ini](https://github.com/banane-dev/GTA6-TradeIn-Sell-Weapons/releases/download/v1.0.1/TradeIn.ini) · [Notes de version](https://github.com/banane-dev/GTA6-TradeIn-Sell-Weapons/releases/tag/v1.0.1)

**Mode Histoire** · [English](../README.md) · [Deutsch](Deutsch.md) · [Prix des 90 modèles](Prix.md) · [Réglages](#personnaliser-tradein)

![Valeur dans la roue des armes et offres pour le Scorpio Akulus et le couteau de survie](../assets/TradeIn-Cover.jpg)

Un **couteau de survie** vaut normalement **110 $**. Si un armurier propose **+50 % sur les lames**, tu peux lui revendre le même couteau pour **165 $**. TradeIn affiche la valeur dans la roue des armes et les primes des magasins sur la carte.

> [!IMPORTANT]
> **Fais une sauvegarde manuelle à part avant ta première vente.** Une seule pression suffit pour vendre. Les ventes enregistrées restent dans ta sauvegarde après la désinstallation.

## Captures en jeu

| 1 · Vérifier la valeur dans la roue | 2 · Choisir Vendre des armes |
|---|---|
| [![Couteau de survie sélectionné dans la roue, valeur de 110 $](../assets/screenshots/01-Weapon-Wheel.jpg)](../assets/screenshots/01-Weapon-Wheel.jpg) | [![Vendre des armes avec X à côté du menu d’achat sur Y](../assets/screenshots/02-Sell-Weapons.jpg)](../assets/screenshots/02-Sell-Weapons.jpg) |

[![Offre de 1 050 $ pour le Scorpio Akulus et de 110 $ pour le couteau de survie](../assets/screenshots/03-Shop-Offers.jpg)](../assets/screenshots/03-Shop-Offers.jpg)

Le **couteau de survie** vaut **110 $** dans la roue et au comptoir. L’armurière propose **1 050 $** pour le **Scorpio Akulus** sélectionné. La prime de **45 %** concerne uniquement les pistolets-mitrailleurs.

## Installation

**GTA VI en mode Histoire 1.0.2.1** sous Windows x64 (build 1794606036). Mode solo uniquement. Utilisez une seule version de ViceHook.

1. Faites une sauvegarde manuelle à part. Fermez le jeu et décompressez le ZIP.
2. Copiez `TradeIn.asi`, `TradeIn.ini` et `Localization\TradeIn` dans **un seul** dossier.
   - **VISE avec son interface ViceHook** — utilisez `plugins` à côté de l’exécutable, y compris sur VODKA Continued avec VISE. Sur LarpMoreBetter, il s’agit généralement de `bin\plugins`.
   - **ViceHook autonome** sur VODKA, larp ou un autre environnement compatible — activez les mods natifs et utilisez le dossier `mods` actif contenant `ViceHook.dll`.
3. Conservez votre fichier INI lors des mises à jour. Fusionnez les dossiers Localization. Relancez le jeu en mode Histoire. Sélectionnez une arme que vous pouvez lâcher. Fermez le menu d’achat et regardez le vendeur. Maintenez LT et appuyez sur X, ou utilisez X ou V au clavier.

**Erreur 1114 ou 126 ?** Vérifiez que le chargeur fournit ViceHook et qu’il existe une seule copie de ce fichier ASI. Après redémarrage, consultez `Vise.log` pour VISE ou `ViceHook.log` pour ViceHook autonome.

Activez la surcouche pour les indications de secours. Conservez `%LOCALAPPDATA%\TradeIn`. En cas de doute, vérifiez l’argent et l’inventaire avant de sauvegarder.

Le fichier **TradeIn.asi** proposé séparément est identique à celui du ZIP. Remplace uniquement ce fichier pour garder tes réglages et tes traductions lors d’une mise à jour. Sans fichier INI, le mod utilise les valeurs par défaut. L’anglais et l’allemand sont intégrés. Le ZIP comprend le fichier INI commenté et les 18 traductions.

## Chez l’armurier

Ferme la roue et le menu d’achat. Adresse-toi au vendeur d’une armurerie ou au comptoir des armes d’un prêteur sur gages compatible. Dans la liste des offres, le nombre à côté de **Vendre des armes** indique les places restantes.

| Action | Manette | Clavier |
|---|---|---|
| Voir les offres | Maintenir **LT** et appuyer sur **X** | **X** ou **V** face au vendeur |
| Choisir une arme | Haut ou bas avec la croix ou le stick gauche | **↑** ou **↓** |
| Vendre l’arme sélectionnée | Une pression sur **A** | Une pression sur **Entrée** |
| Revenir | **B** | **Échap** ou **Retour arrière** |

**Y** ouvre toujours le menu d’achat. Si le vendeur utilise déjà **X**, appuie sur **V** au clavier. Vérifie le prix avant de confirmer. Si le montant change à cet instant, vérifie la nouvelle offre et confirme de nouveau. Maintenir le bouton ne déclenche pas une deuxième vente.

Une pression sur **A** ou **Entrée** lance immédiatement le retrait de l’arme sélectionnée. Dès que le jeu confirme le retrait, TradeIn te verse le montant affiché une seule fois. Attends le paiement avant de recharger ta partie. [Guide illustré en anglais](../assets/TradeIn-Guide.jpg)

## Prix et primes

- Le prix de départ correspond à **35 %** de la valeur de référence du modèle. Les pièces compatibles montées et la finition active ajoutent chacune un supplément. Les montants sont arrondis par tranches de 5 $. Le plafond est fixé à **85 %** de la base applicable.
- Un Klose K17 rapporte **340 $**, puis **370 $** avec un canon lourd et **395 $** avec la finition « Abstract Paint Job » en plus. Une prime de 50 % porte cette dernière offre à **595 $**. Le [tableau des prix](Prix.md) signale les 21 valeurs de référence estimées.
- Par défaut, chaque magasin offre chaque jour **15 à 50 %** de plus pour une des douze catégories. À proximité du magasin, la roue tient compte de cette prime. La roue d’équipement du véhicule permet de consulter la valeur. Pour vendre, porte l’arme jusqu’au comptoir.
- Chaque magasin reprend **deux armes sur 24 heures de jeu**. Chaque place se libère 24 heures après la vente correspondante. Jason et Lucia partagent cette limite pour le même inventaire. Une horloge sur la carte et un message indiquent la pause. Les achats et les modifications restent possibles.

## Quelles armes peut-on vendre ?

Tu peux revendre les armes ramassées ou achetées que ton personnage porte et peut lâcher. À équipement égal, le prix est le même. Les objets de mission, les munitions, les piles d’explosifs et les armes impossibles à identifier avec certitude sont exclus.

**Les variantes légendaires sont protégées par défaut.** Avec `SellLegendaryWeapons=1`, l’armurier accepte une variante équipée, clairement identifiée et que tu peux lâcher. `LegendaryMultiplier=3.0` triple sa valeur de base arrondie avant la prime. Si plusieurs variantes partagent le même identifiant et que celui-ci reste dans l’armoire après paiement, un second paiement est bloqué pour cet identifiant.

## Personnaliser TradeIn

Ferme le jeu et fais une copie de `TradeIn.ini`. Modifie les valeurs après `=` dans la section `[TradeIn]`, enregistre le fichier et relance le jeu. Les commentaires en anglais de [TradeIn.ini](../TradeIn.ini) expliquent les 18 réglages, leurs valeurs par défaut et les plages autorisées, avec des exemples.

Pour autoriser **quatre ventes par magasin sur douze heures de jeu**, choisis `SalesPerShop=4` et `WindowHours=12`. Chaque place se libère séparément. Avec `Language=fr`, les menus du mod passent en français. Les noms des objets suivent la langue du jeu.

## Aide et désinstallation

- **Option grisée ?** Vérifie que le paiement entier tient dans la limite de **20 000 $** en espèces, que le magasin peut encore reprendre une arme et que tu peux la lâcher.
- **Option absente ?** Cherche `TradeIn 1.0.1:` et `merchant=1` dans `Vise.log` ou `ViceHook.log`. Certaines armes n’ont pas d’aperçu en magasin. Si tu peux sélectionner la ligne, tu peux vendre l’arme au prix indiqué.
- **« Remettre … déjà payée » ?** Cette option concerne une ancienne transaction. Utilise-la uniquement si tu as déjà reçu la somme et portes toujours l’arme. Elle ne donne lieu à aucun nouveau paiement.
- **Vente incertaine ?** Vérifie ton argent et ton inventaire avant de sauvegarder. En cas d’écart, recharge ta sauvegarde précédente. Le retrait et le paiement sont distincts. TradeIn ne relance pas automatiquement un paiement incertain. Garde l’historique dans `%LOCALAPPDATA%\TradeIn`. Les sauvegardes qui partagent le même inventaire utilisent cet historique. Une vente interrompue peut y bloquer les reprises.
- **Désinstallation** · Ferme le jeu et retire uniquement `TradeIn.asi`, `TradeIn.ini` et `Localization\TradeIn`.

Les trois captures en jeu montrent la roue, l’option de vente et les offres. La couverture et le guide associent des captures en jeu à des icônes générées par IA.

Par **banane-dev** · [Compilation et tests](Building.md) · [Crédits et licences](../NOTICES.txt)
