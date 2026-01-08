# GIT WORKFLOW & CONVENTIONAL COMMITS

***Ce document explique comment travailler proprement avec Git dans notre projet, en suivant un workflow simple et des conventions de commits standardisées.***

---

## Arborescence des branches

![workflow](/images/gitflow.png)

### 🔹 `main`
- Contient **le code stable** et validé (prod ou livrable).
- **Ne jamais** pousser directement dessus.

### 🔹 `dev`
- Branche d’intégration où toutes les features sont mergées avant de passer sur `main`.
- Sert à tester les nouvelles fonctionnalités ensemble.

### 🔹 `feat-(votre prénom)`
- Branche de travail personnelle.
- Elle sert à ce que chacun avance sur sa part du travail, même si ça touche aux mêmes fichiers.
- Si deux personnes modifient la même zone, il y aura un conflit à résoudre, mais en théorie vous travaillez sur des parties différentes, donc les conflits resteront rares et simples

- **exemple** : feat-louis


##  Conventions de Commit 

| Type | Quand l’utiliser | Exemple de message |
|------|------------------|--------------------|
| **feat:** | Quand tu ajoutes une **nouvelle fonctionnalité** | `feat: ajout bouton play again` |
| **fix:** | Quand tu **corriges un bug** ou un comportement inattendu | `fix: correction ... ` |
| **docs:** | Quand tu modifies ou ajoutes de la **documentation** (README, doc interne…) | `docs: mise à jour du guide git` |
| **build:** | Quand tu modifies les **dépendances** ou la **configuration du projet** (gtk, pkg-config) | `build: mise à jour des dépendances pkg-config` |
| **test:** | Quand tu ajoutes ou modifies des **tests** (unitaires, intégration, etc.) | `test: ajout des tests pour la fonction ...` | 
 **chore:** | Quand tu fais des tâches diverses (nettoyage, .gitignore…) | `chore: nettoyage dossier src` |


#### **Format :**

- objectif du commit (feat:, docs:, chore:)
- Toujours en **minuscule**, **sans point final**.  
- commit = action claire (pas de romans).  


## Workflow quotidien

###  🔹  Mettre à jour main (réservé au chef de projet)
Etapes : 
1. git checkout <branche_souhaiter>
2. git pull
3. git merge <branche-perso>
4. git push


```bash
git checkout main
git pull origin main
git merge origin/dev
git push origin main
```

###  ⚠️ Suivre l'ordre suivant :

###  🔹  1. Mettre ta branche à jour avec dev

```bash
git fetch origin
git checkout feat-(votre prenom)
git merge origin/dev
```

###  🔹  2. Travailler sur ta branche feature
```bash
# fais ton code
git add .
git commit -m "feat: ajout du module ..."
git push
```
### 3.  🔹  Envoyer ta feature sur dev

```bash
git push origin feat-(votre prenom)
```

## ⚠️ Erreurs à éviter

### ❌ Ne jamais commit sur main
### ❌ Ne pas merger directement vers main
### ❌ Ne pas travailler sur dev sans branch dédiée (feat-<prénom>)
### ❌ Ne pas faire de commit vide ou flou ("update", "fix bug", etc.)
### ❌ Ne pas oublier git pull origin dev avant de merge

## Pour plus de détails

**Conventional Commits** :
https://www.conventionalcommits.org/en/v1.0.0/

**GitFlow** : https://www.atlassian.com/git/tutorials/comparing-workflows/gitflow-workflow