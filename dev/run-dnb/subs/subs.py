"""Subs for drum and bass, best first in each family: python3 subs.py > subs.txt, then level.py on it."""
import sys, os; sys.path.insert(0, os.path.dirname(os.path.dirname(os.path.abspath(__file__)))); from recipe import *
def sound(n, **k): row(n, SUB, {'UPhase': 1, **k})
T = dict(O2Wave=6)  # Osc 2 plays a table
if __name__ == '__main__':
    print('# subs')
    # pure and weighted
    sound('Still Pond Sub', FType=13, Cutoff=1300, FKey=.5, AAtt=3, Glide=35)
    sound('Bowling Ball Sub', ADec=420, ASus=.45, ADecC=.3, ARel=110, Cutoff=500, DistType=13, DistDrive=.25, DistMix=.3)
    sound('River Stone Sub', O2Level=.8, O3Wave=2, O3Oct=2, O3Level=.3, FType=8, Cutoff=1200, FKey=1, VMode=1, Glide=0, ARel=45)
    sound('Slow Elevator Sub', Glide=210, ARel=200, AAtt=6, FType=5, Cutoff=800, FDrive=.1, FDriveType=0, FKey=.5)
    # for a phone
    sound('Handset Hum Sub', O2Level=.8, O3Wave=3, O3Oct=3, O3Semi=7, O3Level=.2, AAtt=2, FType=8, Cutoff=1200)
    sound('Rowing Boat Sub', InsModel=34, Ins1=.15, Ins2=.2, Ins3=.1, Ins4=0, Ins5=.9, Ins6=.3, O1Level=.25, O1Oct=2, O2Level=.8, Cutoff=900)
    sound('Church Cellar Sub', O2Level=.8, O3Wave=6, O3Table=5, O3Pos=.3, O3Oct=2, O3Level=.4, FType=13, Cutoff=1100, AAtt=6, ARel=180, Glide=70)
    sound('Warm Brick Sub', FType=5, Cutoff=1100, FDrive=.45, FDriveType=1, FKey=.7, L2To=6, L2Amt=.3, L2Wave=1, L2Sync=3)
    sound('Paper Crane Sub', **T, O2Table=9, O2Pos=.13, L2To=28, L2Amt=.12, L2Wave=0, L2Sync=2, Cutoff=800, FType=5)
    # knocking subs and 808s
    sound('Rolled Carpet 808', PEnv=7, FDec=70, FSus=0, ADec=1500, ASus=0, ADecC=-.2, ARel=160, DistType=4, DistDrive=.55, DistMix=.55, Cutoff=1000, VMode=1)
    sound('Packed Earth 808', O2Level=.9, O3Wave=4, O3Oct=2, Wave=6, O3Level=.35, PEnv=5, FDec=30, FSus=0, FEnv=.2, Cutoff=800, FKey=1, ADec=1100, ASus=0, ARel=130, VMode=1, CMix=.5, CPush=3, CLow=120)
    sound('Stairwell Drop Sub', PEnv=12, FDec=150, FSus=0, FDecC=.3, ADec=900, ASus=.8, ARel=110, DistType=16, DistDrive=.4, DistMix=.5, Cutoff=700)
    sound('Short Fuse 808', PEnv=19, FDec=26, FSus=0, ADec=420, ASus=0, ADecC=.3, ARel=60, DistType=17, DistDrive=.45, DistMix=.5, Cutoff=650, FKey=.5, VMode=1)
    sound('Rubber Boot 808', PEnv=12, FDec=45, FSus=0, FDecC=.4, ADec=800, ASus=0, ARel=120, Glide=110, DistType=2, DistDrive=.25, DistMix=.35, Cutoff=900)
