"""Generates docs/ChessModel.xmi (UML 2.1 / XMI 2.1) from the C++ headers, for Visual Paradigm.

Usage (from the repository root): python -I tools/uml/generate_xmi.py

Classes, structs, enums, attributes, operations (with parameters, visibility, static / abstract)
and base classes are read from the code, so the model always matches it. Packages, associations
between our own classes, a few "uses" dependencies and the use cases are added here.

In Visual Paradigm: File > Import > XMI..., then drag the classes from the Model Explorer onto a
class diagram (the relationships are drawn by themselves). See docs/VisualParadigm.md.
"""
import re
from pathlib import Path
from xml.sax.saxutils import quoteattr

ROOT = Path(__file__).resolve().parents[2]
OUTPUT = ROOT / "docs" / "ChessModel.xmi"

# Which folder goes into which package. API is a sub-package of ChessLogic.
SOURCES = [
    ("API", "ChessLogic/API/*.h"),
    ("ChessLogic", "ChessLogic/*.h"),
    ("ChessUI", "ChessUI/*.h"),
    ("ChessTests", "ChessTests/*.h"),
    ("ChessTests", "ChessTests/*.cpp"),
]
PACKAGE_PARENTS = {"API": "ChessLogic"}
PACKAGE_TITLES = {
    "ChessLogic": "ChessLogic (static library)",
    "API": "API (public interface of ChessLogic)",
    "ChessUI": "ChessUI (SFML)",
    "ChessTests": "ChessTests (GTest + GMock)",
    "UseCases": "Chess Game (use cases)",
    "Types": "External types",
}

# Type aliases from the code, so attributes point at the class they hold.
ALIASES = {
    "IGamePtr": "IGame", "IGameListenerPtr": "IGameListener", "IGameListenerWeakPtr": "IGameListener",
    "IPieceInfoPtr": "IPieceInfo", "PiecePtr": "Piece", "PositionList": "Position", "DirectionList": "Direction",
}
CONTAINERS = ("vector", "array", "map", "list", "PositionList", "DirectionList")
# Small value types: shown as attribute types, not as association lines.
VALUE_TYPES = {"Position", "Direction", "CastlingSide", "Theme", "MenuEntry"}

# Relationships the attribute types cannot tell: the kind of aggregation and the multiplicity.
ASSOCIATION_OVERRIDES = {
    ("Board", "m_squares"): ("composite", "0", "32"),
    ("Game", "m_listeners"): ("shared", "0", "*"),
    ("App", "m_listener"): ("composite", "1", "1"),
    ("App", "m_game"): ("none", "1", "1"),
    ("UIGameListener", "m_history"): ("composite", "0", "*"),
}
DEPENDENCIES = [
    ("Game", "InvalidMoveException", "throws"),
    ("Game", "OutOfBoundsException", "throws"),
    ("Game", "InvalidStateException", "throws"),
    ("Piece", "Board", "reads"),
    ("BoardView", "IGame", "reads"),
    ("MoveHistoryView", "MoveRecord", "shows"),
    ("App", "Theme", "applies"),
    ("MenuScreen", "MenuEntry", "uses"),
    ("GameOverOverlay", "EGameOverAction", "returns"),
]

ACTOR = "Player"
# Use case names are "subject + predicate": who does it and what they do.
USE_CASES = [
    ("startGame", "Player starts a new game"),
    ("makeMove", "Player makes a move"),
    ("selectPiece", "Player selects a piece and sees its legal moves"),
    ("promotePawn", "Player promotes a pawn"),
    ("seeState", "Player sees the game state"),
    ("seeHistory", "Player sees the move history"),
    ("gameOverChoice", "Player plays again or returns to the menu"),
    ("restartGame", "Player restarts the game"),
    ("chooseTheme", "Player chooses a theme"),
    ("backToMenu", "Player returns to the main menu"),
    ("toggleFullscreen", "Player toggles fullscreen"),
    ("exitApp", "Player exits the application"),
]
ACTOR_USE_CASES = ["startGame", "makeMove", "seeState", "seeHistory", "restartGame", "chooseTheme",
                   "backToMenu", "toggleFullscreen", "exitApp"]
INCLUDES = [("makeMove", "selectPiece")]
EXTENDS = [("promotePawn", "makeMove", "pawn reaches the last rank"),
           ("gameOverChoice", "makeMove", "checkmate, stalemate or draw")]


# ---------------------------------------------------------------- parsing

def strip_comments(text):
    text = re.sub(r"/\*.*?\*/", " ", text, flags=re.S)
    text = re.sub(r"//[^\n]*", "", text)
    return "\n".join(line for line in text.splitlines() if not line.lstrip().startswith("#"))


def matching_brace(text, open_index):
    depth = 0
    for index in range(open_index, len(text)):
        if text[index] == "{":
            depth += 1
        elif text[index] == "}":
            depth -= 1
            if depth == 0:
                return index
    raise ValueError("unbalanced braces")


def split_top_level(text, separator=","):
    parts, depth, current = [], 0, ""
    for char in text:
        if char in "<([{":
            depth += 1
        elif char in ">)]}":
            depth -= 1
        if char == separator and depth == 0:
            parts.append(current)
            current = ""
        else:
            current += char
    if current.strip():
        parts.append(current)
    return [part.strip() for part in parts]


def clean(text):
    return re.sub(r"\s+", " ", text).strip()


def split_type_and_name(declaration):
    declaration = clean(re.sub(r"=.*$", "", declaration))
    declaration = re.sub(r"\{.*\}$", "", declaration).strip()
    match = re.match(r"^(.*?)([A-Za-z_]\w*)$", declaration)
    if not match:
        return declaration, ""
    return clean(match.group(1)), match.group(2)


def parse_function(statement, class_name):
    """statement: a declaration like 'static PiecePtr Produce(EPieceType type, EColor color)'."""
    mock = re.match(r"^MOCK_METHOD\((.*)\)$", statement)
    if mock:
        parts = split_top_level(mock.group(1))
        params = [split_type_and_name(p) for p in split_top_level(parts[2].strip("()")) if p]
        return {"name": parts[1], "return": parts[0], "params": params, "static": False,
                "abstract": False, "constructor": False}

    depth, open_index = 0, -1
    for index, char in enumerate(statement):
        if char == "<":
            depth += 1
        elif char == ">":
            depth -= 1
        elif char == "(" and depth == 0:
            open_index = index
            break
    head = statement[:open_index].strip()
    depth, close_index = 0, -1
    for index in range(open_index, len(statement)):
        if statement[index] == "(":
            depth += 1
        elif statement[index] == ")":
            depth -= 1
            if depth == 0:
                close_index = index
                break
    params_text = statement[open_index + 1:close_index]
    suffix = statement[close_index + 1:]

    name_match = re.search(r"(operator\s*[^\s(]+|~?[A-Za-z_]\w*)$", head)
    name = clean(name_match.group(1))
    prefix = head[:name_match.start()].split()
    flags = {"static", "virtual", "explicit", "inline", "constexpr", "friend"}
    return_type = clean(" ".join(word for word in prefix if word not in flags))
    params = []
    for param in split_top_level(params_text):
        if param and param != "void":
            params.append(split_type_and_name(param))
    return {
        "name": name,
        "return": return_type,
        "params": params,
        "static": "static" in prefix,
        "abstract": bool(re.search(r"=\s*0\s*$", suffix)),
        "constructor": name == class_name or name == "~" + class_name,
    }


def parse_class_body(body, class_name, default_access):
    attributes, operations, aliases = [], [], {}
    access = default_access
    statement = ""
    index = 0
    while index < len(body):
        char = body[index]
        if char == ":" and statement.strip() in ("public", "private", "protected") and body[index + 1:index + 2] != ":":
            access = statement.strip()
            statement = ""
        elif char == "{":
            end = matching_brace(body, index)
            text = clean(statement)
            if re.match(r"^(struct|class|enum)\b", text):
                statement = ""                         # nested type: skipped
                index = body.index(";", end) if ";" in body[end:end + 3] else end
            elif "(" in text and not re.search(r"=\s*$", text):
                operations.append({**parse_function(text.split(" : ")[0] if ") :" in text else text, class_name), "access": access})
                statement = ""
            else:
                statement += body[index:end + 1]       # brace initializer
            index = end
        elif char == ";":
            text = clean(statement)
            statement = ""
            alias = re.match(r"^using\s+([A-Za-z_]\w*)\s*=\s*(.+)$", text)
            if alias:
                aliases[alias.group(1)] = alias.group(2)
            elif text and not re.match(r"^(using|friend|typedef|enum|class|struct)\b", text):
                is_function = "(" in re.sub(r"operator\s*\S+?\s*\(", "operator(", text).split("=")[0] or "operator" in text
                if is_function or text.startswith("MOCK_METHOD"):
                    operations.append({**parse_function(text, class_name), "access": access})
                else:
                    static = bool(re.match(r"^(static|constexpr|static constexpr|static const)\b", text))
                    text = re.sub(r"^(static\s+)?(constexpr\s+|const\s+(?=\S+\s+[A-Z_]+\b))?", "", text)
                    type_name, name = split_type_and_name(re.sub(r"\{.*\}", "", text))
                    if name:
                        attributes.append({"name": name, "type": type_name, "access": access, "static": static})
        else:
            statement += char
        index += 1
    return attributes, operations, aliases


def parse_file(path, package):
    text = strip_comments(path.read_text(encoding="utf-8-sig", errors="replace"))
    found, taken = [], []
    header = re.compile(r"\b(enum\s+class|class|struct)\s+([A-Za-z_]\w*)\s*(?::\s*([^{;]+))?\{")
    for match in header.finditer(text):
        if any(start <= match.start() < end for start, end in taken):
            continue                                    # nested in a class already read
        open_index = match.end() - 1
        close_index = matching_brace(text, open_index)
        taken.append((match.start(), close_index))
        kind, name, bases = match.group(1), match.group(2), match.group(3) or ""
        body = text[open_index + 1:close_index]
        element = {"name": name, "package": package, "file": path.relative_to(ROOT).as_posix(),
                   "bases": [re.sub(r"^(public|protected|private)\s+", "", base).strip() for base in split_top_level(bases)]}
        if kind.startswith("enum"):
            element.update(kind="enum", literals=[re.sub(r"=.*$", "", item).strip() for item in split_top_level(body) if item.strip()])
        else:
            attributes, operations, aliases = parse_class_body(body, name, "public" if kind == "struct" else "private")
            element.update(kind=kind, attributes=attributes, operations=operations, aliases=aliases)
        found.append(element)
    return found


# ---------------------------------------------------------------- model

class Model:
    def __init__(self):
        self.ids = {}
        self.counter = 0

    def new_id(self, hint):
        self.counter += 1
        return f"{re.sub(r'[^A-Za-z0-9]', '_', hint)}_{self.counter}"


KNOWN_NAMES = set()


def core_type(type_text):
    """'std::shared_ptr<UIGameListener>' -> 'UIGameListener'; 'const PieceRenderer&' -> 'PieceRenderer'."""
    words = re.findall(r"[A-Za-z_]\w*", type_text)
    known = [w for w in words if w in KNOWN_NAMES or w in ALIASES]
    if known:
        return known[0]
    keep = [w for w in words if w not in ("const", "std", "sf", "shared_ptr", "weak_ptr", "unique_ptr", "optional",
                                            "vector", "array", "map", "pair", "size_t", "unsigned")]
    return keep[-1] if keep else type_text


def main():
    elements = []
    for package, pattern in SOURCES:
        for path in sorted(ROOT.glob(pattern)):
            for element in parse_file(path, package):
                # Test files: only the fixtures and helpers declared there, not GTest macros.
                if path.suffix == ".cpp" and "::testing::Test" not in " ".join(element["bases"]):
                    continue
                elements.append(element)
    by_name = {}
    for element in elements:
        by_name.setdefault(element["name"], element)    # first definition wins
    elements = list(by_name.values())
    KNOWN_NAMES.update(by_name)

    model = Model()
    for element in elements:
        element["id"] = model.new_id(element["name"])
        is_interface = element["name"].startswith("I") and element["name"][1:2].isupper() and element["kind"] == "class" \
            and element["operations"] and all(op["abstract"] or op["static"] or op["name"].startswith("~") for op in element["operations"])
        element["xmi"] = "uml:Enumeration" if element["kind"] == "enum" else ("uml:Interface" if is_interface else "uml:Class")
        element["abstract"] = element["kind"] != "enum" and any(op["abstract"] for op in element.get("operations", []))

    types = {}

    def type_ref(type_text, owner=None):
        local = (owner or {}).get("aliases", {})
        word = core_type(type_text)
        if word in local:
            # A type alias declared inside the class, e.g. UIGameListener::Move.
            label = f'{owner["name"]}::{word}'
            types.setdefault(label, model.new_id("T_" + label))
            return types[label]
        name = ALIASES.get(core_type(type_text), core_type(type_text))
        if name in by_name:
            return by_name[name]["id"]
        label = clean(re.sub(r"^const\s+(?!char\b)", "", type_text).replace("&", ""))
        if label not in types:
            types[label] = model.new_id("T_" + label)
        return types[label]

    associations = []
    for element in elements:
        for attribute in element.get("attributes", []):
            word = core_type(attribute["type"])
            target = ALIASES.get(word, word)
            if word in element.get("aliases", {}) or target in VALUE_TYPES:
                continue
            if target not in by_name or target == element["name"] or by_name[target]["kind"] == "enum":
                continue
            held_by_value = not re.search(r"[&*]|shared_ptr|weak_ptr|Ptr\b|Ptr,", attribute["type"])
            many = any(container in attribute["type"] for container in CONTAINERS)
            aggregation, lower, upper = ("composite" if held_by_value else "none"), ("0" if many else "1"), ("*" if many else "1")
            aggregation, lower, upper = ASSOCIATION_OVERRIDES.get((element["name"], attribute["name"]), (aggregation, lower, upper))
            attribute["association"] = model.new_id(f"A_{element['name']}_{attribute['name']}")
            attribute.update(aggregation=aggregation, lower=lower, upper=upper)
            associations.append((element, attribute, by_name[target]))

    out = ['<?xml version="1.0" encoding="UTF-8"?>',
           '<xmi:XMI xmi:version="2.1" xmlns:xmi="http://schema.omg.org/spec/XMI/2.1" xmlns:uml="http://schema.omg.org/spec/UML/2.1">',
           '<uml:Model xmi:type="uml:Model" xmi:id="ChessGameModel" name="ChessGame">']

    def attr(name, value):
        return f" {name}={quoteattr(str(value))}"

    def write_multiplicity(owner_id, lower, upper, indent):
        out.append(f'{indent}<lowerValue xmi:type="uml:LiteralInteger" xmi:id="{owner_id}_lower" value="{lower}"/>')
        upper_value = "-1" if upper == "*" else upper
        out.append(f'{indent}<upperValue xmi:type="uml:LiteralUnlimitedNatural" xmi:id="{owner_id}_upper" value="{upper_value}"/>')

    def is_list(type_text):
        return any(re.search(r"\b" + container + r"\b", type_text) for container in CONTAINERS)

    def write_element(element, indent):
        head = f'{indent}<packagedElement xmi:type="{element["xmi"]}" xmi:id="{element["id"]}"{attr("name", element["name"])} visibility="public"'
        if element["abstract"] and element["xmi"] == "uml:Class":
            head += ' isAbstract="true"'
        out.append(head + ">")
        inner = indent + "  "
        if element["kind"] == "struct":
            out.append(f'{inner}<ownedComment xmi:type="uml:Comment" xmi:id="{element["id"]}_c" body="struct"/>')
        for base in element.get("bases", []):
            base_name = core_type(base)
            if base_name not in by_name:
                continue
            if by_name[base_name]["xmi"] == "uml:Interface" and element["xmi"] != "uml:Interface":
                out.append(f'{inner}<interfaceRealization xmi:type="uml:InterfaceRealization" xmi:id="{element["id"]}_realizes_{base_name}"'
                           f' client="{element["id"]}" supplier="{by_name[base_name]["id"]}" contract="{by_name[base_name]["id"]}"/>')
            else:
                out.append(f'{inner}<generalization xmi:type="uml:Generalization" xmi:id="{element["id"]}_extends_{base_name}" general="{by_name[base_name]["id"]}"/>')
        for literal in element.get("literals", []):
            out.append(f'{inner}<ownedLiteral xmi:type="uml:EnumerationLiteral" xmi:id="{element["id"]}_{literal}"{attr("name", literal)}/>')
        for index, attribute in enumerate(element.get("attributes", [])):
            attribute_id = f'{element["id"]}_attr{index}'
            line = (f'{inner}<ownedAttribute xmi:type="uml:Property" xmi:id="{attribute_id}"{attr("name", attribute["name"])}'
                    f' visibility="{attribute["access"]}" type="{type_ref(attribute["type"], element)}"')
            if attribute["static"]:
                line += ' isStatic="true"'
            if "association" in attribute:
                attribute["property_id"] = attribute_id
                line += f' association="{attribute["association"]}"'
                if attribute["aggregation"] != "none":
                    line += f' aggregation="{attribute["aggregation"]}"'
                out.append(line + ">")
                write_multiplicity(attribute_id, attribute["lower"], attribute["upper"], inner + "  ")
                out.append(f"{inner}</ownedAttribute>")
            elif is_list(attribute["type"]):
                out.append(line + ">")
                write_multiplicity(attribute_id, "0", "*", inner + "  ")
                out.append(f"{inner}</ownedAttribute>")
            else:
                out.append(line + "/>")
        for index, operation in enumerate(element.get("operations", [])):
            operation_id = f'{element["id"]}_op{index}'
            line = (f'{inner}<ownedOperation xmi:type="uml:Operation" xmi:id="{operation_id}"{attr("name", operation["name"])}'
                    f' visibility="{operation["access"]}"')
            if operation["static"]:
                line += ' isStatic="true"'
            if operation["abstract"]:
                line += ' isAbstract="true"'
            out.append(line + ">")
            parameters = [(f"{operation_id}_p{i}", name, "in", text) for i, (text, name) in enumerate(operation["params"])]
            if operation["return"] and operation["return"] != "void" and not operation["constructor"]:
                parameters.append((f"{operation_id}_return", "", "return", operation["return"]))
            for parameter_id, name, direction, type_text in parameters:
                line = (f'{inner}  <ownedParameter xmi:type="uml:Parameter" xmi:id="{parameter_id}"'
                        f'{attr("name", name) if name else ""} direction="{direction}" type="{type_ref(type_text, element)}"')
                if is_list(type_text):
                    out.append(line + ">")
                    write_multiplicity(parameter_id, "0", "*", inner + "    ")
                    out.append(f"{inner}  </ownedParameter>")
                else:
                    out.append(line + "/>")
            out.append(f"{inner}</ownedOperation>")
        out.append(f"{indent}</packagedElement>")

    def write_package(package, indent):
        out.append(f'{indent}<packagedElement xmi:type="uml:Package" xmi:id="pkg_{package}"{attr("name", PACKAGE_TITLES[package])}>')
        for element in elements:
            if element["package"] == package:
                write_element(element, indent + "  ")
        for owner, attribute, target in associations:
            if owner["package"] != package:
                continue
            association_id = attribute["association"]
            other_end = f"{association_id}_end"
            out.append(f'{indent}  <packagedElement xmi:type="uml:Association" xmi:id="{association_id}"'
                       f' memberEnd="{attribute["property_id"]} {other_end}">')
            out.append(f'{indent}    <ownedEnd xmi:type="uml:Property" xmi:id="{other_end}" type="{owner["id"]}" association="{association_id}"/>')
            out.append(f"{indent}  </packagedElement>")
        for client, supplier, label in DEPENDENCIES:
            if by_name.get(client, {}).get("package") == package and supplier in by_name:
                out.append(f'{indent}  <packagedElement xmi:type="uml:Usage" xmi:id="dep_{client}_{supplier}"{attr("name", label)}'
                           f' client="{by_name[client]["id"]}" supplier="{by_name[supplier]["id"]}"/>')
        for child, parent in PACKAGE_PARENTS.items():
            if parent == package:
                write_package(child, indent + "  ")
        out.append(f"{indent}</packagedElement>")

    for package in ("ChessLogic", "ChessUI", "ChessTests"):
        write_package(package, "  ")

    out.append(f'  <packagedElement xmi:type="uml:Package" xmi:id="pkg_UseCases"{attr("name", PACKAGE_TITLES["UseCases"])}>')
    out.append(f'    <packagedElement xmi:type="uml:Actor" xmi:id="actor_{ACTOR}"{attr("name", ACTOR)}/>')
    for key, name in USE_CASES:
        out.append(f'    <packagedElement xmi:type="uml:UseCase" xmi:id="uc_{key}"{attr("name", name)}>')
        for source, target in INCLUDES:
            if source == key:
                out.append(f'      <include xmi:type="uml:Include" xmi:id="inc_{source}_{target}" addition="uc_{target}"/>')
        for source, target, condition in EXTENDS:
            if source == key:
                out.append(f'      <extend xmi:type="uml:Extend" xmi:id="ext_{source}_{target}"{attr("name", condition)} extendedCase="uc_{target}"/>')
        out.append("    </packagedElement>")
    for key in ACTOR_USE_CASES:
        association_id = f"assoc_{ACTOR}_{key}"
        out.append(f'    <packagedElement xmi:type="uml:Association" xmi:id="{association_id}" memberEnd="{association_id}_a {association_id}_u">')
        out.append(f'      <ownedEnd xmi:type="uml:Property" xmi:id="{association_id}_a" type="actor_{ACTOR}" association="{association_id}"/>')
        out.append(f'      <ownedEnd xmi:type="uml:Property" xmi:id="{association_id}_u" type="uc_{key}" association="{association_id}"/>')
        out.append("    </packagedElement>")
    out.append("  </packagedElement>")

    out.append(f'  <packagedElement xmi:type="uml:Package" xmi:id="pkg_Types"{attr("name", PACKAGE_TITLES["Types"])}>')
    for label, type_id in sorted(types.items()):
        out.append(f'    <packagedElement xmi:type="uml:DataType" xmi:id="{type_id}"{attr("name", label)}/>')
    out.append("  </packagedElement>")
    out.append("</uml:Model>")
    out.append("</xmi:XMI>")

    OUTPUT.write_text("\n".join(out) + "\n", encoding="utf-8")
    print(f"{OUTPUT.relative_to(ROOT)}: {len(elements)} classes/enums, {len(associations)} associations, "
          f"{len(types)} external types, {len(USE_CASES)} use cases")
    for package in ("API", "ChessLogic", "ChessUI", "ChessTests"):
        names = [e["name"] for e in elements if e["package"] == package]
        print(f"  {package}: {', '.join(names)}")


if __name__ == "__main__":
    main()
