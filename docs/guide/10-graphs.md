# Graphs and stable ids

Use `Arena[T]` when values refer to each other. The arena owns the values;
an `Id[T]` identifies one slot without keeping its value alive. This lets
you build cycles while keeping one place responsible for freeing them.

```mana
import arena.{Arena, Id};

struct Node {
    name: str;
    next: Option[Id[Node]];
}

fn main() {
    var nodes: Arena[Node] = Arena();
    let first = nodes.insert(Node(name = "first", next = .None));
    let second = nodes.insert(Node(name = "second", next = .Some(first)));
    if let .Some(node) = nodes.get_mut(first) {
        node.next = .Some(second);
    }
    for (id, node) in nodes {
        print(node.name);
        print(nodes.contains(id));
    }
    nodes.remove(first);
    print(nodes.contains(first));
}
```

`insert` takes a value and returns its id. `get` reads it, and `get_mut`
lets you change it. Both return `.None` after the value is removed.
`remove` returns the owned value, which you can use or let drop.

An arena reuses empty slots. Each insertion gets a new generation, so an
old id never refers to a replacement in that slot. Use an id with the
arena that created it; ids do not identify their arena.

Keep ids in graph edges and caches. Keep a view from `get` or `get_mut`
only while you use it: the compiler prevents changes that could
invalidate that view. Iteration returns `(id, value)` pairs in slot order
and skips removed values. `len` counts the values still present.

When `nodes` leaves its scope, it drops every remaining node. The cycle
between the ids does not retain either node.
