#ifndef BOOK386_DOS_MIDI_H
#define BOOK386_DOS_MIDI_H

void dos_midi_begin(int output);
void dos_midi_event(unsigned int status, unsigned int first, unsigned int second);

#endif
