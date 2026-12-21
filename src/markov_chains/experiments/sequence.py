import numpy as np

chordpatterns = {
    "maj":  (1, 0, 0, 0, 1, 0, 0, 1, 0, 0, 0, 0),
    "min":  (1, 0, 0, 1, 0, 0, 0, 1, 0, 0, 0, 0),
    "dim":  (1, 0, 0, 1, 0, 0, 1, 0, 0, 0, 0, 0),
    "7":    (1, 0, 0, 0, 1, 0, 0, 1, 0, 0, 1, 0),
    "maj7": (1, 0, 0, 0, 1, 0, 0, 1, 0, 0, 0, 1),
    "m7":   (1, 0, 0, 1, 0, 0, 0, 1, 0, 0, 1, 0),
}

def nametopattern(name):
    return chordpatterns[name]

def miditonumber(number):
    return (number-24) % 12

def notes(song):
    sequence = []
    for track in song.song.tracks:
        for n in track.notes:
            sequence.append((miditonumber(n.pitch), n.duration))

    return sequence

def intervals(song):
    sequence = []
    for track in song.song.tracks:
        lastpitch = None
        for n in track.notes:
            if lastpitch is not None:
                sequence.append((n.pitch - lastpitch, n.duration))
            lastpitch = n.pitch

    return sequence


def patterntovector(pattern):
    vector = [0.0] * 12
    for element in pattern:
        vector[element % 12] = 1
    return vector

def dot(a, b):
    # sizes must match
    return sum([a[i]*b[i] for i in range(len(a))])

def closestmatch(notes):
    vector = patterntovector(notes)
    bestpattern = (0, "maj")
    highestmatch = 0
    for root in range(0,12):
        for name, pattern in chordpatterns.items():
            dotproduct = dot(pattern, vector) - 0.1*sum(pattern)
            if dotproduct > highestmatch:
                highestmatch = dotproduct
                bestpattern = (root, name)
        vector =  vector[1:] + [vector[0]]
    return bestpattern

def chords(song, snap_ticks=128, step_ticks=256):
    events = []
    for track in song.song.tracks:
        if track.idx == 10:
            continue
        for note in track.notes:
            dur = note.duration
            s = round(note.onset / snap_ticks) * snap_ticks
            e = round((note.onset + dur) / snap_ticks) * snap_ticks
            if e <= s:
                e = s + snap_ticks
            events.append((s, 1, note.pitch))
            events.append((e, -1, note.pitch))

    if not events:
        return []

    events.sort(key=lambda x: (x[0], x[1]))

    active_notes = {}
    packets = []
    prev_time = events[0][0]

    for t, ev_type, p in events:
        if t > prev_time and active_notes:
            packets.append((prev_time, t, list(active_notes.keys())))

        if ev_type == 1:
            active_notes[p] = active_notes.get(p, 0) + 1
        else:
            active_notes[p] -= 1
            if active_notes[p] <= 0:
                del active_notes[p]
        prev_time = t

    recognized_chords = []
    for start_t, end_t, curr_notes in packets:
        if len([n % 12 for n in curr_notes]) < 2:
            continue

        root, name = closestmatch(curr_notes)
        # delta = max(1, round((end_t - start_t) / step_ticks))

        if (
                recognized_chords
                and recognized_chords[-1][0] == root
                and recognized_chords[-1][1] == name
        ):
            #prev_r, prev_q, prev_d = recognized_chords[-1]
            prev_r, prev_q = recognized_chords[-1]
            recognized_chords[-1] = (prev_r, prev_q) # , prev_d + delta)
        else:
            recognized_chords.append((root, name)) # , delta))

    states = []
    # for chord in recognized_chords:
    #     states.append((chord[0], chord[1]))
    for i in range(1, len(recognized_chords)):
        # prev_root, _, _ = recognized_chords[i - 1]
        prev_root, _ = recognized_chords[i - 1]
        # curr_root, curr_quality, curr_delta = recognized_chords[i]
        curr_root, curr_quality = recognized_chords[i]

        root_jump = (curr_root - prev_root) % 12
        states.append((root_jump, curr_quality)) # , curr_delta))

    return states