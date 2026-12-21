from midi_parser import *
import sequence
from collections import Counter, defaultdict
import random
from pathlib import Path

notes = ['C', 'C#', 'D', 'D#', 'E', 'F', 'F#', 'G', 'G#', 'A', 'A#', 'B']
transitions = defaultdict(Counter)



def generate_counts(sequence, order=2):
    global transitions
    if len(sequence) < order:
        return
    for i in range(len(sequence) - order):
        context = tuple(sequence[i:i+order])
        nextstate = sequence[i+order]

        transitions[context][nextstate] += 1


def applytemperature(weights, temperature):
    max_w = max(weights)
    return [(w/max_w) ** (1/temperature) for w in weights]

def nextnote(context, temperature=1.0):
    global transitions
    if context not in transitions or not transitions[context]:
        return random.choice(list(transitions.keys()))[0]

    possibilities = transitions[context]
    states = list(possibilities.keys())
    weights = list(possibilities.values())

    if temperature < 0.01:
        max_idx = weights.index(max(weights))
        return states[max_idx]
    scaled_weights = applytemperature(weights, temperature)

    chosen_state = random.choices(states, weights=scaled_weights, k=1)[0]
    return chosen_state


def main():
    # catalog = Path("tracks/bach/")
    # a = None
    # for element in catalog.rglob("*.mid"):
    #     if element.is_file():
    #         print(element.name)
    #         a = MidiFile(str(element))
    #         try:
    #             a.parse()
    #         except ValueError:
    #             print(element.name,"is invalid, omitting from training")
    #             continue
    #         generate_counts(sequence.chords(a), 2)

    a = MidiFile("tracks/bach/chorales/01ausmei.mid")
    a.parse()

    generate_counts(sequence.chords(a), 2)

    currnote = 7 # G
    lastnotes = [(2, "min"), (4, "maj")] # ii V (expected (7, "maj") -> I)
    # lastnotes = [(0,"maj"), (5, "maj"), (2, "maj")] # I IV V (expected (5, "maj") -> I)
    for _ in range(16):
        nextnoteval = nextnote(tuple(lastnotes), 0.5)
        currnote = (currnote + nextnoteval[0]) % 12
        # currnote = nextnoteval[0]
        print("Note:", lastnotes, ":", notes[currnote % 12], nextnoteval[1])
        lastnotes.append(nextnoteval)
        lastnotes.pop(0)

if __name__ == '__main__':
    main()