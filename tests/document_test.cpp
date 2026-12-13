#include "dg/ui/Document.hpp"

#include "check.hpp"

#include <filesystem>
#include <fstream>

using namespace dg;

namespace {

Entity entity(const char* key, double x, double y)
{
    Entity e;
    e.key = key, e.type = "chest", e.x = x, e.y = y;
    return e;
}

Map sampleMap()
{
    Map m;
    m.origin.code = "TEST";
    m.resize(12, 10);
    Room r;
    r.id = 0;
    r.bounds = {2, 2, 6, 5};
    for (int y = 2; y < 7; ++y)
        for (int x = 2; x < 8; ++x) {
            r.cells.push_back({x, y});
            m.cells[{x, y}] = Cell::Room;
            m.roomIds[{x, y}] = 0;
        }
    m.rooms.push_back(r);
    return m;
}

} // namespace

int main()
{
    const auto path = std::filesystem::temp_directory_path() / "dungeon-ui-document-test.json";
    std::filesystem::remove(path);
    exportTo(sampleMap(), path);
    {
        Document d(path, "furniture", {"Test", "1"});
        CHECK(!d.changed() && !d.canUndo() && d.layer().entities.empty());
        d.undo();
        d.redo();

        const int a = d.add(entity("a", 3.5, 3.5)), b = d.add(entity("b", 5.5, 3.5));
        CHECK(a != b && d.changed());
        d.select(b);
        CHECK(d.selected() && d.selected()->key == "b");

        // A whole drag is undone at once.
        d.beginGesture();
        for (int i = 1; i <= 20; ++i) {
            Entity e = *d.layer().find(a);
            e.x = 3.5 + i * 0.1;
            e.id = 77; // ignored
            d.change(a, e);
        }
        d.endGesture();
        CHECK(d.layer().find(a)->x > 5.4 && !d.layer().find(77));
        d.undo();
        CHECK(d.layer().find(a)->x == 3.5 && d.layer().find(b));
        d.redo();
        CHECK(d.layer().find(a)->x > 5.4);
        d.undo();

        // Nothing to undo when nothing has happened.
        d.beginGesture();
        d.change(a, *d.layer().find(a));
        d.endGesture();
        CHECK(d.canRedo());

        d.undo(); // b is gone, hence not selected any more
        CHECK(!d.layer().find(b) && !d.selected());
        const int c = d.add(entity("c", 4.5, 4.5));
        CHECK(c != b && !d.canRedo()); // its id is not given again

        // A generator replaces everything at once, and its seed is kept.
        const int before = d.layer().nextId;
        d.select(c);
        d.replaceAll({entity("g1", 2.5, 2.5), entity("g2", 3.5, 2.5)}, "SEED");
        CHECK(d.layer().entities.size() == 2 && d.layer().seed == "SEED" && !d.selected());
        CHECK(d.layer().entities[0].id == before && d.layer().entities[1].id == before + 1);
        d.undo();
        CHECK(d.layer().find(c) && d.layer().seed.empty());
        d.redo();
        CHECK(d.layer().seed == "SEED" && !d.layer().find(c));
        d.undo();
        // With the settings of the generation.
        d.replaceAll({entity("g1", 2.5, 2.5)}, "SEED", Json{{"density", "high"}});
        CHECK(d.layer().data["density"] == "high");
        d.replaceAll({entity("g1", 2.5, 2.5)}, "OTHER");
        CHECK(d.layer().data["density"] == "high" && d.layer().seed == "OTHER");
        d.undo();
        d.undo();
        CHECK(d.layer().data.is_null() && d.layer().seed.empty());

        CHECK(d.pick(3.6, 3.5, 0.5) == a && d.pick(4.4, 4.4, 0.5) == c && !d.pick(10, 9, 0.5));
        const int above = d.add(entity("above", 3.5, 3.5));
        CHECK(d.pick(3.5, 3.5, 0.5) == above);
        d.select(above);
        d.remove(above);
        d.remove(1234);
        CHECK(!d.selected());

        // The anomalies follow the changes.
        CHECK(d.anomalies().empty());
        const int twin = d.add(entity("a", 5.5, 5.5));
        CHECK(!d.anomalies().empty());
        Entity renamed = *d.layer().find(twin);
        renamed.key = "other";
        d.change(twin, renamed);
        CHECK(d.anomalies().empty());
        d.undo();
        CHECK(!d.anomalies().empty());
        d.redo();

        // Another editor saves in the meantime.
        Document lights(path, "lighting", {"Other", "1"});
        lights.add(entity("torch", 2.5, 2.5));
        lights.save();
        d.save();
        CHECK(!d.changed() && d.canUndo());
        d.undo();
        CHECK(d.changed());
        d.redo();
        CHECK(!d.changed());
        CHECK(!d.file().layers.contains("lighting"));
        d.add(entity("unsaved", 6.5, 5.5));
        d.reloadOthers();
        CHECK(d.file().layers.contains("lighting") && d.changed() && d.layer().entities.size() == 4);
    }
    {
        const Document d(path, "furniture", {"Test", "1"});
        CHECK(d.layer().entities.size() == 3 && d.layer().author.name == "Test");
        CHECK(d.file().layers.contains("lighting"));
    }
    {
        // A copy elsewhere keeps everything, with the layer as it is now; the
        // first file is left as it was.
        const auto copy = std::filesystem::temp_directory_path() / "dungeon-ui-document-copy.json";
        std::filesystem::remove(copy);
        Document d(path, "furniture", {"Test", "1"});
        d.add(entity("only in the copy", 4.5, 4.5));
        d.saveAs(copy);
        CHECK(d.path() == copy && !d.changed());
        const MapFile first = readMap(path), second = readMap(copy);
        CHECK(first.layers.at("furniture").entities.size() == 3 && second.layers.at("furniture").entities.size() == 4);
        CHECK(second.layers.contains("lighting") && second.layers.at("lighting") == first.layers.at("lighting"));
        CHECK(toJson(second.map) == toJson(first.map));
        d.saveAs(copy); // the same file: saved
        CHECK(readMap(copy).layers.at("furniture").entities.size() == 4);
        std::filesystem::remove(copy);
    }
    bool thrown = false;
    try {
        Document d(path, "not a layer!", {"Test", "1"});
    } catch (const MapError&) {
        thrown = true;
    }
    CHECK(thrown);
    std::filesystem::remove(path);
    return failures ? 1 : 0;
}
