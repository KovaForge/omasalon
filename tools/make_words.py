#!/usr/bin/env python3
"""Writes data/words.txt, the words that may be sent after the hairdresser has spoken (app/heard.h).

Usage: tools/make_words.py FOLDER

FOLDER is an unpacked SCOWL 2020.12.07 (wordlist.sourceforge.net), scowl-2020.12.07.tar.gz with SHA-256
5587667caa20c4891390c2d42dbb4d5c4c3f41bee77af1457ece3ba23fb859cc. Its sizes 10 and 20 are common words only,
without names. Its notice goes to data/words.LICENSE.
"""
import pathlib
import shutil
import sys

LISTS = ("english-words.10 english-words.20 english-contractions.10 australian-words.10 australian-words.20 "
         "british-words.10 british-words.20 american-words.10 american-words.20").split()
# Words that children use in a salon and that the lists of common words lack. The speech model writes American
# spellings, so both are here.
CHILDREN = """hair hairdresser curl curls curly fringe ponytail braid plait bun purple turquoise orange pink golden
hello hi hey bye yes yeah yep nope okay ok please wow ooh mum mummy dad daddy grandma grandpa birthday princess unicorn
dinosaur kitten puppy cat dog rainbow sparkly pretty cute lovely shampoo scissors mirror haircut blonde i'm i'll i'd
it's don't can't you're that's what's let's didn't won't isn't favourite breakfast pancakes pizza ice cream i a color
colors colour colours favorite strawberry vanilla milkshake dinosaurs unicorns puppies kittens cats dogs rabbit bunny
pony horse teddy doll fairy fairies pirate superhero mermaid butterfly ladybird bubble bubbles glitter snip comb
hairbrush headband ribbon ribbons clip clips bow bows swing swings slide playground picnic cupcake cupcakes cookie
cookies lollipop banana bananas grapes noodles pasta sandwich giggle giggles tickle tickles silly yummy fluffy bouncy
wiggly sleepy hungry thirsty goodnight goodbye thanks kindy sunny rainy beach pool football soccer drawing painting
crayons princesses dragon dragons monkey elephant giraffe lion tiger penguin fish bird duck chicken cow pig sheep frog
bee snail spiky shiny straighter curlier shorter longer brush brushed brushing brushes color colored coloring colour
coloured colouring cut cuts cutting curled curling straighten straightened straightening trim trimmed trimming dye dyed
dyeing braided washed washing combed combing mom mommy bangs"""


def main():
    scowl = pathlib.Path(sys.argv[1])
    data = pathlib.Path(__file__).resolve().parent.parent / "data"
    words = set(CHILDREN.split())
    for name in LISTS:
        words |= {line.strip().lower() for line in (scowl / "final" / name).read_text("latin-1").splitlines()}
    words.discard("")
    (data / "words.txt").write_text("".join(w + "\n" for w in sorted(words)), "utf-8")
    shutil.copyfile(scowl / "Copyright", data / "words.LICENSE")
    print(len(words), "words")


if __name__ == "__main__":
    main()
