import shutil
import tempfile
from pathlib import Path


def before_scenario(context, scenario):
    context.tmp = Path(tempfile.mkdtemp(prefix="block-game-test-"))
    context.scores_path = context.tmp / "scores.txt"
    context.seed = 1
    context.proc = None


def after_scenario(context, scenario):
    if context.proc:
        context.proc.stdin.close()
        context.proc.stdout.close()
        context.proc.wait()
    shutil.rmtree(context.tmp)
