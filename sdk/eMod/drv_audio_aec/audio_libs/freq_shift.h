

#ifndef FREQ_SHIFT_H
#define FREQ_SHIFT_H

typedef struct freq_shift_ref{	
	int			freqS;
	int			sampleRate;
	int			sample;
	short		*buffer;
	short		*output;
	int			*bpbuf;
	int			*bpfilter;
	int			*hilbuf;
	int			*dbuf;
}freq_shift_ref_t;


int freq_shift_init(freq_shift_ref_t *sfreq,int SampleRate);
void freq_shift_end(freq_shift_ref_t *sfreq);
void freq_shift(freq_shift_ref_t *sfreq, short *buffer, short *output, int SampleNum);

#endif

