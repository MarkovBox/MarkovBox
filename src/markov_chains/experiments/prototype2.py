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
    catalog = Path("tracks/bach/")

    for element in catalog.rglob("*.mid"):
        if element.is_file():
            print(element.name)
            a = MidiFile(str(element))
            try:
                a.parse()
            except ValueError:
                print(element.name,"is invalid, omitting from training")
                continue
            generate_counts(sequence.intervals(a), 2)


    # lastnotes = [(9, 512), (7, 512), (6, 512)]
    currnote = 6 # A
    lastintervals = [(-2, 512), (-2, 512)]
    for _ in range(16):
        nextnoteval = nextnote(tuple(lastintervals), 0.1)
        currnote += nextnoteval[0]
        print("Note:", lastintervals, ":", notes[currnote % 12], nextnoteval[1])
        lastintervals.append(nextnoteval)
        lastintervals.pop(0)

if __name__ == '__main__':
    main()