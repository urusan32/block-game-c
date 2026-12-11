import json
import subprocess
from pathlib import Path

from behave import given, then, when

DRIVER = Path(__file__).resolve().parents[2] / "build" / "driver"
ROWS, COLS = 20, 10
OPTIONS = ["Music", "Music volume", "Sound effects", "Starting level"]


def launch(context):
    if context.proc:
        context.proc.stdin.close()
        context.proc.stdout.close()
        context.proc.wait()
    context.proc = subprocess.Popen(
        [str(DRIVER), str(context.scores_path), str(context.seed)],
        stdin=subprocess.PIPE, stdout=subprocess.PIPE, text=True)
    context.events = []
    send(context, "state")


def send(context, command):
    context.proc.stdin.write(command + "\n")
    context.proc.stdin.flush()
    context.state = json.loads(context.proc.stdout.readline())
    context.events += context.state["events"]


def start_game(context):
    launch(context)
    send(context, "press Enter")
    assert context.state["screen"] == "playing"


def equal(actual, expected):
    assert actual == expected, f"expected {expected!r}, got {actual!r}"


def lines_of(text):
    return [line.strip() for line in text.strip().splitlines()]


def piece_columns(context):
    return sorted({c for _, c in context.state["piece"]})


def piece_rows(context):
    return sorted({r for r, _ in context.state["piece"]})


# ---- setting up ----

@given('the game has been launched')
def step(context):
    launch(context)


@given('a new game')
def step(context):
    start_game(context)


@given('a new game with random seed {seed:d}')
def step(context, seed):
    context.seed = seed
    start_game(context)


@given('a game at level {level:d}')
def step(context, level):
    start_game(context)
    send(context, f"lines {level * 10}")
    equal(context.state["level"], level)


@given('{n:d} lines have been cleared')
def step(context, n):
    send(context, f"lines {n}")


@given('the score is {n:d}')
def step(context, n):
    send(context, f"score {n}")


@given('the stack is')
def step(context):
    """The picture is the bottom of the board."""
    rows = lines_of(context.text)
    for i, row in enumerate(rows):
        equal(len(row), COLS)
        send(context, f"board {ROWS - len(rows) + i} {row}")


@given('the top rows are')
def step(context):
    for i, row in enumerate(lines_of(context.text)):
        equal(len(row), COLS)
        send(context, f"board {i} {row}")


@given('the falling piece is {shape:w}')
@when('the piece {shape:w} is released')
def step(context, shape):
    send(context, f"spawn {shape}")


@given('scores.txt contains')
def step(context):
    context.scores_path.write_text("\n".join(lines_of(context.text)) + "\n")


@given('scores.txt is a directory')
def step(context):
    context.scores_path.mkdir()


@given('a full high score list where the lowest score is {low:d}')
def step(context, low):
    context.scores_path.write_text(
        "".join(f"AAA {low + i * 100} 1\n" for i in range(10)))


# ---- doing things ----

@when('the player presses {keys}')
def step(context, keys):
    for key in keys.replace(",", " ").split():
        send(context, f"press {key}")


@when('the player taps {key:w} {n:d} times')
def step(context, key, n):
    for _ in range(n):
        send(context, f"press {key}")


@when('the player holds {key:w}')
def step(context, key):
    send(context, f"hold {key}")


@when('the player lets go of {key:w}')
def step(context, key):
    send(context, f"release {key}")


@when('{ms:d} ms pass')
def step(context, ms):
    send(context, f"wait {ms}")


@when('the stack reaches the top')
def step(context):
    for row in range(2):
        send(context, f"board {row} .#########")
    send(context, "spawn O")


@when('the game is closed and launched again')
def step(context):
    launch(context)


@when('{n:d} pieces are played')
def step(context, n):
    context.sequence = []
    for _ in range(n):
        context.sequence.append(context.state["shape"])
        send(context, "press Space")
        for row in range(ROWS):     # keep the board empty so the game goes on
            send(context, f"board {row} " + "." * COLS)


# ---- checking ----

@then('the board is')
@then('the bottom of the board is')
def step(context):
    rows = lines_of(context.text)
    equal(context.state["board"][-len(rows):], rows)


@then('the board is empty')
def step(context):
    equal(context.state["board"], ["." * COLS] * ROWS)


@then('the board is {rows:d} rows by {cols:d} columns')
def step(context, rows, cols):
    equal([len(r) for r in context.state["board"]], [cols] * rows)


@then('the piece is at columns {a:d}-{b:d} and rows {c:d}-{d:d}')
def step(context, a, b, c, d):
    """Rows and columns count from 0 at the top left."""
    cols, rows = piece_columns(context), piece_rows(context)
    equal((cols[0], cols[-1], rows[0], rows[-1]), (a, b, c, d))


@then('the piece looks like')
def step(context):
    cells, cols, rows = context.state["piece"], piece_columns(context), piece_rows(context)
    picture = ["".join("#" if [r, c] in cells else "." for c in range(cols[0], cols[-1] + 1))
               for r in range(rows[0], rows[-1] + 1)]
    equal(picture, lines_of(context.text))


@then('every group of 7 pieces contains all 7 shapes')
def step(context):
    seq = context.sequence
    assert seq and len(seq) % 7 == 0
    for i in range(0, len(seq), 7):
        equal(sorted(seq[i:i + 7]), sorted("IOTSZJL"))


@then('the groups are not all in the same order')
def step(context):
    seq = context.sequence
    assert len({tuple(seq[i:i + 7]) for i in range(0, len(seq), 7)}) > 1


@then('the {name:w} is {n:d}')
def step(context, name, n):
    equal(context.state[name], n)


@then('the gravity interval is {n:d} ms')
def step(context, n):
    equal(context.state["interval"], n)


@then('the "{name}" screen is shown')
def step(context, name):
    equal(context.state["screen"], name)


@then('the selected menu item is "{name}"')
def step(context, name):
    equal(context.state["menu"], name)


@then('the game exits')
def step(context):
    assert context.state["quit"]


@then('the "{name}" option is {value:w}')
def step(context, name, value):
    equal(context.state["options"][OPTIONS.index(name)], value)


@then('the {name:w} music plays')
def step(context, name):
    equal(context.state["music"], name)


@then('no music plays')
def step(context):
    equal(context.state["music"], "none")


@then('the sound "{name}" was played')
def step(context, name):
    assert name in context.events, context.events


@then('the sound "{name}" was not played')
def step(context, name):
    assert name not in context.events, context.events


@then('the player is asked for initials')
def step(context):
    assert context.state["entering"]


@then('the player is not asked for initials')
def step(context):
    assert not context.state["entering"]


@then('the initials are "{text}"')
def step(context, text):
    equal(context.state["initials"], text)


@then('the high scores are')
def step(context):
    equal(context.state["scores"], lines_of(context.text))


@then('there are no high scores')
def step(context):
    equal(context.state["scores"], [])


@then('scores.txt holds')
def step(context):
    equal(lines_of(context.scores_path.read_text()), lines_of(context.text))


@then('entry {n:d} is highlighted')
def step(context, n):
    equal(context.state["highlight"], n - 1)


@then('no entry is highlighted')
def step(context):
    equal(context.state["highlight"], -1)


@given('the bottom {n:d} rows are full except the last column')
def step(context, n):
    for row in range(ROWS - n, ROWS):
        send(context, f"board {row} #########.")


@given('an upright I piece is above the last column')
def step(context):
    """Leaves the piece in rows 1-4, so a hard drop to the floor is 15 rows."""
    send(context, "spawn I")
    send(context, f"wait {context.state['interval']}")
    send(context, "press X")
    for _ in range(COLS):
        send(context, "press Right")
    send(context, f"wait {context.state['interval']}")
    equal((piece_columns(context), piece_rows(context)), ([9], [1, 2, 3, 4]))
