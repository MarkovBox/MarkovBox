import numpy as np
# from scipy.sparse import issparse, csr_array
from midi_parser import *
from pathlib import Path
from collections import Counter

notes = ['C', 'C#', 'D', 'D#', 'E', 'F', 'F#', 'G', 'G#', 'A', 'A#', 'B']
totalnotes = 0
lengths = set()


def miditoname(number):
    return (number-24) % 12

def constructsequence(song):
    # currently from ONE TRACK, doesnt take length into consideration
    global lengths, totalnotes
    sequence = []
    for track in song.song.trakcs:
        for n in track.notes:
            sequence.append((miditoname(n.pitch), n.duration))
            lengths.add(n.duration)
            totalnotes += 1

    return sequence, lengths


def rowindex(lastNotes):
    index = 0
    order = len(notes)
    mult = 1
    for note in lastNotes[::-1]:
        index += mult*note[0]
        index += lengths.index(note[1])
        mult *= order
    return index


def columnindex(note):
    return note[0]*len(lengths) + lengths.index(note[1])

def valueofindex(index):
    duration = index % len(lengths)
    note = (index-duration)/len(lengths)
    return (int(note), lengths[duration])


def generate_counts(sequence, notelengths, order=1):
    notelengthsn = len(notelengths)
    markov = np.zeros(((len(notes)*notelengthsn)**order, len(notes)*notelengthsn), np.float32())
    lastNotes = []
    for note in sequence:
        if len(lastNotes) < order:
            lastNotes.append(note)
            continue
        markov[rowindex(lastNotes)][columnindex(note)] += 1

        lastNotes.append(note)
        lastNotes.pop(0)
    return markov


def normalize_markov(markov):
    for r in markov:
        rowsum = sum(r)
        if rowsum > 0:
            r /= sum(r)
    return markov


def nextNote(lastnotes, transitions):
    rowsum = sum(transitions[rowindex(lastnotes)])
    if rowsum == 1:
        return np.random.choice(range(0, 12*len(lengths)),
                                1,
                                p=transitions[rowindex(lastnotes)])[0]
    else:
        return np.random.choice(range(0, 12*len(lengths)), 1)[0]


def main():
    global lengths
    a = MidiFile("hello2.mid")
    a.parse()
    sequence = constructsequence(a)
    markov = generate_counts(sequence, lengths, 3)
    transitions = normalize_markov(markov)
    lastnotes = [(9, 512), (7, 512), (6, 512)]
    lengths = list(sorted(lengths))
    for _ in range(10):
        nextnote = nextNote(lastnotes, transitions)
        nextnotevalue = valueofindex(nextnote)
        print("Note:", lastnotes, ":", notes[nextnotevalue[0]], nextnotevalue[1])
        lastnotes.append(nextnotevalue)
        lastnotes.pop(0)


if __name__ == '__main__':
    main()
