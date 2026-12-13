# dungeon-ui

La base commune des éditeurs : fenêtre, menu et document modifiable. Bibliothèque C++20,
qui s'appuie sur [`dungeon-render`](https://github.com/christophedlr-ia/Dungeon-Render).

| En-tête | Contenu |
|---|---|
| `dg/ui/MapWindow.hpp` | fenêtre qui affiche une carte : zoom, déplacement, plein écran, messages |
| `dg/ui/Camera.hpp` | partie de la carte visible à l'écran |
| `dg/ui/SidePanel.hpp` | menu de gauche : boutons et champs de saisie |
| `dg/ui/Dialog.hpp` | boîte de dialogue, au milieu de la fenêtre |
| `dg/ui/FileDialog.hpp` | choix d'un fichier à ouvrir, en parcourant les dossiers ou en saisissant son chemin |
| `dg/ui/ConfirmDialog.hpp` | demande de confirmation avant une action qu'on ne reprend pas à la légère |
| `dg/ui/Toolbar.hpp` | barre d'outils en haut de la carte, en lignes qui passent à la ligne |
| `dg/ui/Trace.hpp` | cases parcourues par la souris bouton enfoncé, sans trou ni doublon |
| `dg/ui/Form.hpp` | boutons et champs, base du menu et des boîtes de dialogue |
| `dg/ui/Widgets.hpp` | bouton, titre de section, infobulle |
| `dg/ui/TextField.hpp` | saisie d'une ligne de texte, accents compris |
| `dg/ui/Theme.hpp` | polices, couleurs, cadres |
| `dg/ui/Document.hpp` | carte ouverte par un éditeur : modification, annulation, enregistrement |

## Dans un projet

```cmake
include(FetchContent)
FetchContent_Declare(dungeon_ui
    GIT_REPOSITORY https://github.com/christophedlr-ia/Dungeon-UI.git
    GIT_TAG v0.2.0)
FetchContent_MakeAvailable(dungeon_ui)
target_link_libraries(mon-editeur PRIVATE dg::ui)
```

Ses dépendances (`dungeon-render` et les siennes, SFML) sont téléchargées automatiquement ; celles de cette famille le sont par `cmake/DungeonLibs.cmake`, à une version fixe. Pour travailler sur leurs sources, il suffit de donner le dossier où elles sont rangées côte à côte (`Dungeon-Core`, `Dungeon-Map`…) :

```sh
cmake -S . -B build -DDG_LIBS_DIR=..
```

Pour une seule d'entre elles : `-DFETCHCONTENT_SOURCE_DIR_DUNGEON_CORE=../Dungeon-Core`.

## Une fenêtre

Chaque programme dérive de `MapWindow`, et son menu de `SidePanel` :

```cpp
class Editor : public dg::MapWindow {
    bool handle(const sf::Event& event) override;  // true : événement utilisé
    void update(float dt) override;
    void drawOverMap(sf::RenderTarget& target) override;
    void drawPanel(sf::RenderTarget& target, float height) override;
};
```

`mouseCell()` donne la case sous la souris, `onScreen()` l'inverse. Un événement que `handle`
n'utilise pas déplace ou zoome la carte.
`reserveRight(largeur)` garde une bande à droite de la carte, où le programme dessine depuis
`drawPanel` (une palette, une liste…).

## Outils à la souris

`Toolbar` affiche des lignes de boutons et de texte au-dessus de la carte ; on les remplace dès que ce
qu'elles montrent change, même depuis l'action d'un de leurs boutons. `Trace` suit la souris bouton
enfoncé : les cases sont dans l'ordre, chacune une fois, et toujours voisines par un côté, même si la
souris va vite. C'est ce qu'il faut pour peindre plusieurs cases d'un geste.

```cpp
dg::Trace trace;
trace.begin(cell);      // bouton enfoncé
trace.extend(cell);     // à chaque mouvement
apply(trace.cells());   // bouton relâché : un seul changement, donc une seule annulation
trace.clear();
```

## Un document

`Document` lit toute la carte, mais ne modifie que la couche de son éditeur :

```cpp
dg::Document document("donjon.json", "furniture", {"Éditeur de mobilier", "1.0"});

document.beginGesture();              // l'utilisateur saisit un objet...
document.change(id, moved);           // ... le déplace ...
document.endGesture();                // ... et le lâche : une seule annulation

document.undo();
document.replaceAll(generated, seed);   // une génération : une seule annulation
document.replaceAll(generated, seed, settings); // ... et ses autres réglages, dans layer.data
document.anomalies();                 // à signaler à l'utilisateur
document.save();                      // garde ce que les autres éditeurs ont enregistré
document.saveAs(other);               // une copie du fichier, tout compris, qui devient le document
```

Un identifiant n'est jamais réattribué, même après une annulation : une autre couche peut
déjà y faire référence.

## Ouvrir ou enregistrer un fichier

SFML n'a pas de fenêtre de choix de fichier : `FileDialog` en tient lieu, dans le style des éditeurs.
Elle montre les sous-dossiers, puis les fichiers de l'extension voulue, les plus récents en premier.

```cpp
dg::FileDialog dialog(fonts(), "Ouvrir un donjon", "json", [this](const std::filesystem::path& file) { open(file); });
dialog.open(directory);   // puis, comme toute boîte de dialogue : handle, update, draw
```

Molette, flèches et pages font défiler la liste, `Retour arrière` remonte d'un dossier ; un chemin
saisi puis validé ouvre le dossier ou le fichier. `listDirectory` donne la même liste, sans fenêtre.

Avec `dg::FileDialog::Mode::Save`, elle choisit où enregistrer : le fichier peut ne pas exister,
l'extension est ajoutée s'il le faut (`withExtension`), et un fichier existant n'est remplacé
qu'après l'avoir choisi deux fois. `open(fichier)` le propose.

## Polices

Elles sont dans `assets/`. `dg_ui_copy_assets(<programme>)` les copie, dans CMake, à côté de
l'exécutable.

## Tests

```sh
cmake -S . -B build
cmake --build build
ctest --test-dir build
```
