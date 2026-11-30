from reportlab.pdfgen import canvas
from reportlab.lib import colors
from reportlab.lib.pagesizes import A4
from reportlab.lib.styles import ParagraphStyle
from reportlab.platypus import Paragraph, Table, TableStyle
from pypdf import PdfReader
from pathlib import Path

OUT=Path('output/pdf/OCKM-TRACKR-Quick-Guide.pdf')
W,H=A4
INK=colors.HexColor('#182D33'); GREEN=colors.HexColor('#176C50'); MINT=colors.HexColor('#E5F3E9'); GRAY=colors.HexColor('#526168'); LINE=colors.HexColor('#D4DDDA')
styles={
 'body':ParagraphStyle('body',fontName='Helvetica',fontSize=10.5,leading=15,textColor=INK,spaceAfter=7),
 'small':ParagraphStyle('small',fontName='Helvetica',fontSize=9.1,leading=12.5,textColor=GRAY),
 'cell':ParagraphStyle('cell',fontName='Helvetica',fontSize=9.6,leading=13,textColor=INK),
 'headcell':ParagraphStyle('headcell',fontName='Helvetica-Bold',fontSize=9.5,leading=13,textColor=colors.white),
}
c=canvas.Canvas(str(OUT),pagesize=A4)
c.setTitle('OCKM TRACKR - Quick Guide');c.setAuthor('OCKM TRACKR');c.setSubject('Keyboard controls, samples, effects and automation for version 0.8')
y=0

def para(s,width=None,style='body',x=42,gap=7):
 global y
 p=Paragraph(s,styles[style]);w,h=p.wrap(width or W-84,H)
 assert y-h>48, (s[:80],y,h)
 p.drawOn(c,x,y-h);y-=h+gap

def header(n,title,subtitle):
 global y
 c.setFillColor(INK);c.rect(0,H-101,W,101,fill=1,stroke=0)
 c.setFillColor(colors.HexColor('#9BE3AD'));c.setFont('Helvetica-Bold',10);c.drawString(42,H-27,'OCKM TRACKR     QUICK GUIDE')
 c.setFillColor(colors.white);c.setFont('Helvetica-Bold',25);c.drawString(42,H-61,title)
 c.setFont('Helvetica',10);c.setFillColor(colors.HexColor('#D0E1DB'));c.drawString(42,H-82,subtitle)
 c.setStrokeColor(LINE);c.line(42,40,W-42,40)
 c.setFont('Helvetica',8);c.setFillColor(GRAY);c.drawString(42,26,'Version 0.8  |  6 November 2026  |  Personal Mac prototype')
 c.drawRightString(W-42,26,f'{n} / 5');y=H-122

def section(title):
 global y
 y-=5;c.setFillColor(GREEN);c.setFont('Helvetica-Bold',13);c.drawString(42,y-13,title);y-=23

def callout(title,body):
 global y
 p=Paragraph('<b>'+title+'</b><br/>'+body,styles['body']);_,h=p.wrap(W-110,H)
 assert y-h-23>48
 c.setFillColor(MINT);c.roundRect(42,y-h-22,W-84,h+22,6,fill=1,stroke=0);p.drawOn(c,55,y-h-10);y-=h+33

def table(headers,rows,widths):
 global y
 cells=[[Paragraph(str(v),styles['headcell']) for v in headers]]+[[Paragraph(str(v),styles['cell']) for v in row] for row in rows]
 t=Table(cells,colWidths=widths,hAlign='LEFT')
 t.setStyle(TableStyle([('BACKGROUND',(0,0),(-1,0),GREEN),('VALIGN',(0,0),(-1,-1),'TOP'),('LEFTPADDING',(0,0),(-1,-1),8),('RIGHTPADDING',(0,0),(-1,-1),8),('TOPPADDING',(0,0),(-1,-1),6),('BOTTOMPADDING',(0,0),(-1,-1),6),('ROWBACKGROUNDS',(0,1),(-1,-1),[colors.HexColor('#F1F5F3'),colors.white]),('LINEBELOW',(0,-1),(-1,-1),.5,LINE)]))
 _,h=t.wrap(W-84,H);assert y-h>48,(headers,y,h);t.drawOn(c,42,y-h);y-=h+12

def page(): c.showPage()

header(1,'Make your first pattern','Samples first. Keyboard first. Learn the tracker as you go.')
para('This is your own Mac sampler/tracker, inspired by tracker workflows. It has <b>16 tracks, 48 instrument slots and a 32-row pattern</b>. It is a new app, not the original Polyend firmware.')
section('Three things to know')
para('<b>Instrument = a sound.</b> Load a sample or create a Braids synth in a numbered slot.<br/><b>Track = a lane through time.</b> Each track plays one sequenced note at a time; its instrument can change on each row.<br/><b>Row = a moment.</b> Music runs down the grid. Four rows make one beat; the full pattern is two bars in 4/4.')
callout('Do I need a track for every drum?','Only when they need to overlap. A kick and hat on the same row need separate tracks. Different hits can share a track if replacing the previous sound is what you want.')
section('A five-minute start')
para('<b>1. Keep your work.</b> Press <b>Command-S</b> and save a named copy before experimenting with an existing pattern.')
para('<b>2. Choose a sample.</b> Open <b>Sample Library</b> with <b>Command-B</b>. Search or filter, then select a sound to preview it. Choose an <b>Empty</b> instrument slot and click <b>Assign</b>. You return to the tracker with that instrument selected.')
para('<b>3. Choose a lane.</b> Click the <b>Note</b> field on an empty track, row 01. The page buttons reveal tracks 1-4, 5-8, 9-12 and 13-16. Choose your loaded slot in the Instrument Bank if needed.')
para('<b>4. Write a beat.</b> Set <b>Entry spacing</b> to 4. Click the Note field again, press <b>Return</b> to enable writing, then tap <b>A</b> four times. At octave 4 this writes C4 on rows 01, 05, 09 and 13. Return toggles writing off again.')
para('<b>5. Listen.</b> Press <b>Space</b> to loop from row 01. Add another sound on another track. Space stops playback; <b>Command-Z</b> undoes your latest pattern edit.')
para('<b>Sample tips:</b> enable One-shot for drums to finish after a key is released. Root note sets the pitch that plays the sample at its original speed. Changing pitch also changes playback duration. Samples must be 60 seconds or shorter.',style='small')
page()

header(2,'Keep your hands on the keys','Click the grid first. The highlighted field tells you what you are editing.')
para('<b>Cmd</b> below means the Mac Command key. <b>Option</b> is also labelled Alt. Shortcuts apply to the pattern grid; text boxes and the sample browser have their own normal editing controls.',style='small')
table(['Keys','What they do'],[
 ('Arrows','Move between rows and fields; continue across track pages.'),
 ('Tab / Shift-Tab','Next / previous track, keeping the same field.'),
 ('Shift-arrows / Shift-click','Extend a rectangular selection.'),
 ('Cmd-A','Select every row and field in the current track.'),
 ('A W S E D F T G Y H U J K O L P ;','Play chromatic notes when the Note field is selected.'),
 ('Z / X','Lower / raise the computer keyboard octave.'),
 ('Return','Toggle Write notes. When off, note keys only audition.'),
 ('[ / ]','Decrease / increase entry spacing (0-16 rows). Zero stays put.'),
 ('. (period)','Insert a note-off in the Note field, then advance by entry spacing.'),
 ('Space / Shift-Space','Play-stop from row 01 / restart playback at the cursor.'),
 ('Cmd-C / Cmd-X / Cmd-V','Copy / cut / paste the selected fields.'),
 ('Cmd-D','Duplicate the selection immediately below it.'),
 ('Delete','Clear selected fields. Clearing an instrument also clears its note.'),
 ('Option-Left / Right','Adjust by 1; in Note, transpose by one semitone.'),
 ('Option-Up / Down','Adjust by 10; in Note, transpose by one octave.'),
 ('Cmd-Z / Shift-Cmd-Z','Undo / redo pattern edits, including a whole fill.'),
 ('Cmd-F / Cmd-E / Cmd-B','Fill From/To / Effects / Sample Library.'),
 ('Cmd-S / Cmd-O / ?','Save project / open project / keyboard help.'),
 ('Escape','Silence voices and clear the grid selection. Space stops sequencing.')
 ],[177,W-84-177])
para('<b>Field entry:</b> type instrument numbers <b>01-48</b>, velocity <b>001-127</b>, or an effect value. Numbers are decimal. A pause of 1.5 seconds starts a fresh number.',style='small')
para('<b>Block editing:</b> paste into the same starting field type you copied. Paste stops at the pattern edge. Option-arrow adjustments affect only the cursor\'s field type within the block; leave the cursor on Note to transpose. Blank notes and note-offs stay unchanged.',style='small')
page()

header(3,'Shape the sound','Instrument defaults for the sound; step effects for musical changes.')
section('Filters and delay: Command-E')
para('Choose the instrument in the Effects panel. Set its filter to <b>Low-pass</b> to soften highs or <b>High-pass</b> to remove lows; adjust <b>Cutoff</b>. Off bypasses filtering. The frequency readout helps you hear what the 0-100 value means.')
para('Raise <b>Delay send</b> to feed that instrument into the shared stereo echo. <b>Echo spacing</b> follows the project tempo. <b>Feedback</b> controls repeats and <b>Delay return</b> controls their level. Tab moves between controls; arrows adjust them; Return returns to the pattern.')
callout('Try this echo','Delay send 35% + 1/8-note spacing + Feedback 35% + Delay return 40%. Start the pattern before opening Effects, or use Audition C4 in the panel. Stop or Panic clears the echoes.')
section('Step effects: choose FX, then enter VAL')
table(['Key / code','Value','Use'],[
 ('<b>P / PAN</b>','000-100','Stereo balance: 0 left, 50 centre, 100 right.'),
 ('<b>L / LPF</b>','000-100','Low-pass cutoff: low values sound darker.'),
 ('<b>H / HPF</b>','000-100','High-pass cutoff: higher values remove more bass.'),
 ('<b>D / DLY</b>','000-100','Delay send percentage; 0 keeps the sound dry.'),
 ('<b>O / OFF</b>','000-099','Sample start offset as a percentage; requires a note.'),
 ('<b>C / CHN</b>','000-100','Chance of playing a note: 0 never, 100 always.')
 ],[99,75,W-84-174])
para('<b>LPF/HPF values</b> map from 30 Hz to 18 kHz, with more resolution at low frequencies. These filters do not yet have resonance. There is one effect command per row.',style='small')
section('Rows without notes now work too')
para('<b>PAN, LPF, HPF and DLY</b> can change a sound already playing on the same sequencer track. They do not restart the sample or affect another track. A new note starts from instrument defaults unless its own row overrides them. A command cannot revive a sample that has already ended.')
para('<b>Two different OFFs:</b> OFF in the <b>Note</b> field releases the track. OFF in the <b>FX</b> field means sample start offset. Blank notes let the current sound continue.',style='small')
para('Instrument settings are shared by every step using that slot. For filtering plus delay on the same note, use instrument defaults alongside the row effect. Pattern undo covers step edits, not changes in the Effects panel.',style='small')
page()

header(4,'Your first automation sweep','One long sound. A few values. Movement without repeated notes.')
section('Fill a filter rise')
para('<b>1.</b> Load a sample lasting at least two seconds. On an empty track, write one C4 on row 01, then turn Write notes off. Leave the following Note fields empty.')
para('<b>2.</b> Return to row 01. Hold <b>Shift</b> and press Down until row 16 is selected. Any field can anchor this selection: Fill uses its row and track range.')
para('<b>3.</b> Press <b>Command-F</b>. Choose <b>Low-pass cutoff</b>. Tab to <b>From</b> and type <b>20</b>; Tab to <b>To</b> and type <b>80</b>. Press <b>Return</b> to fill. Escape cancels.')
para('<b>4.</b> Press <b>Space</b> to hear the sample brighten. Fill adds evenly spaced FX values to every selected row, preserving notes, instruments and velocities. <b>Command-Z</b> undoes the entire fill.')
table(['Row','Note','FX','Value'],[
 ('01','C4','LPF','020'),('02','blank','LPF','024'),('08','blank','LPF','048'),('16','blank','LPF','080')
 ],[65,161,119,W-84-345])
para('Selected landmarks from the 16-row fill. All rows between them also receive values. The sample must still be sounding for later commands to be audible.',style='small')
callout('Other quick experiments','Reverse the endpoints for a closing filter. Fill PAN from 0 to 100 for left-to-right movement, or DLY from 0 to 70 for increasing echoes. A selection spanning several tracks gets the same ramp on each. One selected row uses the From value.')
section('Save, recover and keep exploring')
para('<b>Save named projects with Command-S.</b> Your session also autosaves about two seconds after edits and on normal close. It reopens with playback stopped. Keep original sample files in place: projects reference them rather than copying the audio.')
para('<b>No sound?</b> Check that the instrument slot contains a sample or synth, Level is up, and the Mac output is correct. Click the Note field before playing note keys. For automation, replay from the original note; starting halfway through a sweep does not recreate that note. Library previews are dry.')
para('<b>Current limits:</b> one 32-row pattern; no song arrangement, LFOs, sample envelopes, reverb, resonance, audio export or recording of slider movements yet. Automation is a sequence of row values with short smoothing, not a drawn continuous curve. Polyend/M8 project files are not supported.',style='small')
page()
header(5,'Braids synths & swing','Your instrument bank now holds samples and live synths side by side.')
section('Create a synth from the keyboard')
para('<b>1.</b> Press <b>Shift-Command-S</b>. The editor suggests an empty slot if the selected slot contains a sample. Press <b>Space</b> on <b>Create synth in this slot</b>.')
para('<b>2.</b> Choose a <b>Model</b> with the popup: 47 Braids models cover analogue-style waves, FM, strings, percussion, wavetables and noise. <b>Tab / Shift-Tab</b> moves through controls; <b>arrows</b> adjust by 1; <b>Shift-arrows</b> by 10.')
para('<b>3.</b> Adjust <b>Timbre</b> and <b>Colour</b>. Their jobs vary by model, so listen as you experiment. Attack sets the fade-in; Decay falls to the Sustain level; Release sets the fade after letting go. Time controls span 2 ms to 5 seconds.')
para('<b>4.</b> Press <b>Return / Escape</b> to return to the pattern. Select the Note field and play <b>A W S E D F...</b>, or use MIDI. Return toggles writing. An <b>OFF note</b> releases the synth; a new note on that track replaces it.')
callout('Samples and synths interpret notes differently','For a sample, its root note plays the original recording unchanged - it does not label the sample as musically C. For a synth, the note sets the generated pitch. Root and One-shot are disabled for synths. Percussion models also have their own decay.')
section('Give a held synth note some movement')
para('In the FX field, <b>T</b> selects <b>TIM</b> (Timbre); <b>B</b> selects <b>COL</b> (Colour). Values are 0-100. Both work on blank-note rows and in <b>Command-F - Fill From/To</b>. Sample instruments ignore them. New notes start from the synth patch defaults unless their row overrides a setting.')
para('<b>Command-E</b> adds the existing filters and delay. Patch settings save with your project; pattern edits and fills are undoable. <b>Audition C4</b> holds for 0.6 seconds then releases; hold a note key for a longer sound. <b>Panic</b> silences everything.',style='small')
section('Swing the pattern')
para('Press <b>Command-G</b> to focus Swing. Use arrows, then <b>Return / Escape</b> to return to notes. <b>50%</b> is straight; <b>67%</b> is near a triplet feel; <b>75%</b> is the maximum. Alternate sixteenth rows are delayed while each pair keeps the same total length. Swing affects all sequenced tracks and automation, and saves with the project.')
para('Braids DSP by Emilie Gillet, MIT licensed. OCKM TRACKR is an independent app. Version 0.8 opens older projects; its v5 saves need this version or newer.',style='small')
c.save()
reader=PdfReader(OUT)
assert len(reader.pages)==5
for i,p in enumerate(reader.pages):
 text=p.extract_text();assert len(text)>600,(i,len(text));print(f'Page {i+1}: {len(text)} characters')
print(OUT.resolve())
