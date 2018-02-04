/*
 * FILE: main.c
 *
 * ----------------------------------------------------------------------
 * Copyright (c) 1993, 1994, 1995 Matthias Mutz
 * Copyright (c) 1999 Michael Vanier and the Free Software Foundation
 * Copyright (c) 2008, 2013, 2014 Yann Dirson and the Free Software Foundation
 *
 * GNU SHOGI is based on GNU CHESS
 *
 * Copyright (c) 1988, 1989, 1990 John Stanback
 * Copyright (c) 1992 Free Software Foundation
 *
 * This file is part of GNU SHOGI.
 *
 * GNU Shogi is free software; you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the
 * Free Software Foundation; either version 3 of the License,
 * or (at your option) any later version.
 *
 * GNU Shogi is distributed in the hope that it will be useful, but WITHOUT
 * ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or
 * FITNESS FOR A PARTICULAR PURPOSE.  See the GNU General Public License
 * for more details.
 *
 * You should have received a copy of the GNU General Public License along
 * with GNU Shogi; see the file COPYING. If not, see
 * <http://www.gnu.org/licenses/>.
 * ----------------------------------------------------------------------
 *
 */

#include "gnushogi.h"

#include <signal.h>
#include <getopt.h>


void print_arglist(int argc, char **argv)
{
    int i;

    for (i = 0; i < argc; i++)
        printf("argv[%d] = %s\n", i, argv[i]);

    printf("\n");
}


int
main (int argc, char **argv)
{
    int opt;
    /*
     * Process command-line arguments.
     */

    /* CHECKME: get rid of the '+' syntax? */

    while ((opt = getopt(argc, argv, "ab:B:Chl:L::s:P:RS:r:T:c:tvXx:")) != -1)
    {

        switch (opt)
        {
        case 'a':
            /* Need the "+" syntax here... */
            /* Defaults to true, so it doesn't matter if we notice the
             * '+' symbol anyway we can ignore it an so will getopt */
            /* if POSIXLY_CORRECT is set it will stop parsing on '+' symbols */
            ahead = false;
            break;


        case 'b':
            bookfile = optarg;
#ifdef BINBOOK
            binbookfile = NULL;
#endif
            break;

#ifdef BINBOOK
        case 'B':
            binbookfile = optarg;
            break;
#endif

#ifdef HAVE_LIBCURSES
        case 'C':
            /* Curses interface. */
            display_type = DISPLAY_CURSES;
            dsp = &curses_display;
            break;
#endif

        case 'h':
            /* Defaults to true, so  it doesn't matter if we notice the
             * '+' symbol anyway we can ignore it an so will getopt */
            /* if POSIXLY_CORRECT is set it will stop parsing on '+' symbols */
            hash = false;
            break;

        case 'l':
            Lang = optarg;
            break;

        case 'L':
            strcpy(listfile, optarg);

        case 's':
            strcpy(savefile, optarg);

        case 'P':
            bookmaxply = atoi(optarg);
            break;

        case 'R':
            /* Raw text interface. */
            display_type = DISPLAY_RAW;
            dsp = &raw_display;
            break;

        case 'S':
            booksize = atoi(optarg);
            break;

#if ttblsz
        case 'r':

            rehash = atoi(optarg);

            if (rehash > MAXrehash)
                rehash = MAXrehash;

            break;

        case 'T':

            ttblsize = atoi(optarg);

            if (ttblsize <= MINTTABLE)
                ttblsize = (MINTTABLE) + 1;

            break;

#ifdef HASHFILE
        case 'c':   /* Create or test persistent transposition table. */

            if (optarg)
                filesz = atoi(optarg);
            else
                filesz = vfilesz;

            if ((filesz > 0) && (filesz < 24))
                filesz = (1 << filesz) - 1 + MAXrehash;
            else
                filesz = filesz + MAXrehash;

            if ((hashfile = fopen(HASHFILE, RWA_ACC)) == NULL)
                hashfile = fopen(HASHFILE, WA_ACC);

            if (hashfile != NULL)
            {
                long j;
                struct fileentry n;

                fputs("Filling transposition file, wait!\n", stdout);
                n.f = n.t = 0;
                n.flags = 0;
                n.depth = 0;
                n.sh = n.sl = 0;

                for (j = 0; j < filesz + 1; j++)
                    fwrite(&n, sizeof(struct fileentry), 1, hashfile);

                fclose(hashfile);
            }
            else
            {
                printf("Create failed for %s\n", HASHFILE);
            }

            return 0;

        case 't':   /* Create or test persistent transposition table. */
            hashfile = fopen(HASHFILE, RWA_ACC);

            if (hashfile)
            {
                fseek(hashfile, 0L, SEEK_END);
                filesz = (ftell(hashfile) / (sizeof(struct fileentry))) - 1;
            }

            if (hashfile != NULL)
            {
                long i, j;
                int nr[MAXDEPTH];
                struct fileentry n;

                fputs("Counting transposition file entries, wait!\n", stdout);

                for (i = 0; i < MAXDEPTH; i++)
                    nr[i] = 0;

                fseek(hashfile, 0L, SEEK_END);
                i = ftell(hashfile) / (sizeof(struct fileentry));
                fseek(hashfile, 0L, SEEK_SET);

                for (j = 0; j < i + 1; j++)
                {
                    fread(&n, sizeof(struct fileentry), 1, hashfile);

                    if (n.depth > MAXDEPTH)
                    {
                        printf("ERROR\n");
                        exit(1);
                    }

                    if (n.depth)
                    {
                        nr[n.depth]++;
                        nr[0]++;
                    }
                }

                printf("The file contains %d entries out of max %ld\n", nr[0], i);

                for (j = 1; j < MAXDEPTH; j++)
                    printf("%d ", nr[j]);

                printf("\n");
            }

            return 0;

#endif /* HASHFILE */
#endif /* ttblsz */

        case 'v':
            fprintf(stderr, "gnushogi version %s\n", PACKAGE_VERSION);
            exit(1);


        case 'X':
            /* X interface. */
            display_type = DISPLAY_X;
            dsp = &raw_display;
            break;

        case 'x':

            xwin = optarg;
            break;

        default:
            fputs("Usage: gnushogi [-a] [-t] [-c size] [-s savefile][-l listfile] [-x xwndw]\n", stderr);
            exit(1);
        }

    }

    if ((argc - optind) == 2)
    {
        char *p;

        MaxResponseTime = 100L * strtol(argv[optind], &p, 10);

        if (*p == ':')
        {
            MaxResponseTime = 60L * MaxResponseTime +
                100L * strtol(++p, (char **) NULL, 10);
        }

        TCflag    = false;
        TCmoves   = 0;
        TCminutes = 0;
        TCseconds = 0;
    }

    if (optind + 1 < argc)
    {
        char *p;

        if (argc > 9)
        {
            printf("Time Control Error\n");
            exit(1);
        }

        TCmoves   = atoi(argv[optind]);
        TCminutes = (short)strtol(argv[optind + 1], &p, 10);

        if (*p == ':')
            TCseconds = (short)strtol(p + 1, (char **) NULL, 10);
        else
            TCseconds = 0;

        TCflag = true;
        optind += 3;

        while ((argc - optind) >= 3)
        {
            XCmoves[XC]   = atoi(argv[optind]);
            XCminutes[XC] = (short)strtol(argv[optind + 1], &p, 10);

            if (*p == ':')
                XCseconds[XC] = (short)strtol(p + 1, (char **) NULL, 10);
            else
                XCseconds[XC] = 0;

            if (XCmoves[XC] && (XCminutes[XC] || XCseconds[XC]))
                XC++;
            else
            {
                printf("Time Control Error\n");
                exit(1);
            }
        }

        /* looking for '+' signs */
        for (int i = 0; i < argc; i++) {
            if (argv[i][0] == '+') {
                if (argv[i][1] == 'a' || argv[i][1] == 'h') {
                    optind++;
                }
            }
        }

        if (argc - optind)
        {
            /*
             * If we got here, there are unknown arguments, so issue
             * an error message and quit.
             */

            printf("Invalid command-line arguments:\n");
            print_arglist(optind, argv + optind);
            exit(1);
        }
    }

    if (InitMain() != 0)
        exit(1);

    while (!flag.quit)
    {
        oppptr = (oppptr + 1) % MINGAMEIN;

        if (flag.bothsides && !flag.mate)
            SelectMove(opponent, FOREGROUND_MODE);
        else
            InputCommand(NULL);

        if (opponent == white)
        {
            if (flag.gamein || TCadd)
            {
                TimeCalc();
            }
            else if (TimeControl.moves[opponent] == 0)
            {
                if (XC)
                {
                    if (XCmore < XC)
                    {
                        TCmoves   = XCmoves[XCmore];
                        TCminutes = XCminutes[XCmore];
                        TCseconds = XCseconds[XCmore];
                        XCmore++;
                    }
                }

                SetTimeControl();
            }
        }

        compptr = (compptr + 1) % MINGAMEIN;

        if (!(flag.quit || flag.mate || flag.force))
        {
#ifdef INTERRUPT_TEST
            printf("starting search...\n");
#endif
            SelectMove(computer, FOREGROUND_MODE);

            if (computer == white)
            {
                if (flag.gamein)
                {
                    TimeCalc();
                }
                else if (TimeControl.moves[computer] == 0)
                {
                    if (XC)
                    {
                        if (XCmore < XC)
                        {
                            TCmoves = XCmoves[XCmore];
                            TCminutes = XCminutes[XCmore];
                            TCseconds = XCseconds[XCmore];
                            XCmore++;
                        }
                    }

                    SetTimeControl();
                }
            }
        }
    }

    ExitMain();

    return 0;
}


