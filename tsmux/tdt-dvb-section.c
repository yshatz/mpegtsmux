/*
 * tdt-dvb-section.c -
 * Partly copied from gst-dvb-section.c
 *
 * Copyright (C) 2026 veset.tv
 * Copyright (C) 2013 Edward Hervey
 * Copyright (C) 2011, Hewlett-Packard Development Company, L.P.
 * Copyright (C) 2007 Alessandro Decina
 *               2010 Edward Hervey
 *  Author: Youness Alaoui <youness.alaoui@collabora.co.uk>, Collabora Ltd.
 *  Author: Sebastian Dröge <sebastian.droege@collabora.co.uk>, Collabora Ltd.
 *  Author: Edward Hervey <bilboed@bilboed.com>, Collabora Ltd.
 *
 * Authors:
 *   Jurijs Satcs <jurijs.satcs@veset.tv>
 *   Alessandro Decina <alessandro@nnva.org>
 *   Zaheer Abbas Merali <zaheerabbas at merali dot org>
 *   Edward Hervey <edward@collabora.com>
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Library General Public
 * License as published by the Free Software Foundation; either
 * version 2 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Library General Public License for more details.
 *
 * You should have received a copy of the GNU Library General Public
 * License along with this library; if not, write to the
 * Free Software Foundation, Inc., 51 Franklin St, Fifth Floor,
 * Boston, MA 02110-1301, USA.
 */

#include <gst/mpegts/mpegts.h>

#define BCD_8(num) (((num / 10) << 4) + (num % 10))

static GType _gst_mpegts_section_type = 0;
#define MPEG_TYPE_TS_SECTION (_gst_mpegts_section_type)
GST_DEFINE_MINI_OBJECT_TYPE (GstMpegtsSection, gst_mpegts_section);

/*
 * GENERIC MPEG-TS SECTION
 */
static void
_gst_mpegts_section_free (GstMpegtsSection * section)
{
    GST_DEBUG ("Freeing section type %d", section->section_type);

    if (section->cached_parsed && section->destroy_parsed)
        section->destroy_parsed (section->cached_parsed);

    g_free (section->data);

    g_free (section);
}

static GstMpegtsSection *
_gst_mpegts_section_copy (GstMpegtsSection * section)
{
    GstMpegtsSection *copy;

    copy = g_new0 (GstMpegtsSection, 1);
    gst_mini_object_init (GST_MINI_OBJECT_CAST (copy), 0, MPEG_TYPE_TS_SECTION,
                          (GstMiniObjectCopyFunction) _gst_mpegts_section_copy, NULL,
                          (GstMiniObjectFreeFunction) _gst_mpegts_section_free);

    copy->section_type = section->section_type;
    copy->pid = section->pid;
    copy->table_id = section->table_id;
    copy->subtable_extension = section->subtable_extension;
    copy->version_number = section->version_number;
    copy->current_next_indicator = section->current_next_indicator;
    copy->section_number = section->section_number;
    copy->last_section_number = section->last_section_number;
    copy->crc = section->crc;

    copy->data = g_memdup2 (section->data, section->section_length);
    copy->section_length = section->section_length;
    /* Note: We do not copy the cached parsed item, it will be
     * reconstructed on that copy */
    copy->cached_parsed = NULL;
    copy->offset = section->offset;
    copy->short_section = section->short_section;

    return copy;
}

static GstMpegtsSection *
_gst_mpegts_section_init (guint16 pid, guint8 table_id, GstMpegtsSectionType section_type)
{
    GstMpegtsSection *section;

    section = g_new0 (GstMpegtsSection, 1);
    gst_mini_object_init (GST_MINI_OBJECT_CAST (section), 0, MPEG_TYPE_TS_SECTION,
                          (GstMiniObjectCopyFunction) _gst_mpegts_section_copy, NULL,
                          (GstMiniObjectFreeFunction) _gst_mpegts_section_free);

    section->pid = pid;
    section->table_id = table_id;
    section->current_next_indicator = TRUE;
    section->section_type = section_type;

    return section;
}

static void
_packetize_common_section (GstMpegtsSection * section, gsize length)
{
    guint8 *data;

    section->section_length = length;
    data = section->data = g_malloc (length);

    /* table_id                         - 8 bit uimsbf */
    *data++ = section->table_id;

    GST_WRITE_UINT16_BE (data, (section->section_length - 3) | 0x7000);

    /* short sections do not contain any further fields */
    if (section->short_section)
        return;

    /* Set section_syntax_indicator bit since we do not have a short section */
    *data |= 0x80;
    data += 2;

    /* subtable_extension               - 16 bit uimsbf */
    GST_WRITE_UINT16_BE (data, section->subtable_extension);
    data += 2;

    /* reserved                         - 2  bit
       version_number                   - 5  bit uimsbf
       current_next_indicator           - 1  bit */
    *data++ = 0xC0 |
              ((section->version_number & 0x1F) << 1) |
              (section->current_next_indicator & 0x01);

    /* section_number                   - 8  bit uimsbf */
    *data++ = section->section_number;
    /* last_section_number              - 8  bit uimsbf */
    *data++ = section->last_section_number;
}


static inline void
_packetize_utc_time (guint8 * data, const GstDateTime * dt)
{
    // 16 bits giving the 16 LSBs of MJD followed by 24 bits coded as 6 digits in 4-bit BCD
    // MJD calculation:
    // 1) if M = 1 or M = 2, then L = 1; else L = 0
    // 2) MJD = 14 956 + D + int [ (Y - L) × 365.25] + int [ (M + 1 + L × 12) × 30.6001
    // where Y is year from 1900
    // EXAMPLE:93/10/13 12:45:00 is coded as "0xC079124500"

    int y = gst_date_time_get_year (dt) - 1900;
    int m = gst_date_time_get_month (dt);
    int d = gst_date_time_get_day (dt);
    int h = gst_date_time_get_hour (dt);
    int min = gst_date_time_get_minute (dt);
    int s = gst_date_time_get_second (dt);
    int l = m < 3 ? 1 : 0;

    guint32 mjd =
            14956 + d + (guint32) ((y - l) * 365.25) + (guint32) ((m + 1 +
                                                                   l * 12) * 30.6001);

    GST_WRITE_UINT16_BE (data, (guint16) mjd);
    data += 2;

    *(data++) = BCD_8 (h);
    *(data++) = BCD_8 (min);
    *(data++) = BCD_8 (s);
}

static gboolean
_packetize_tdt (GstMpegtsSection * section)
{
    gsize length;
    GstDateTime *date_time;

    // this refs date_time
    date_time = gst_mpegts_section_get_tdt (section);

    if (date_time == NULL)
        return FALSE;

    /* 3 byte header
       5 byte time */
    length = 8;
    _packetize_common_section (section, length);
    _packetize_utc_time (section->data + 3, date_time);
    gst_date_time_unref (date_time);

    return TRUE;
}

/**
* gst_mpegts_section_from_tdt:
* @date_time: (transfer full): a #GstDateTime to create the #GstMpegtsSection from
*
* Ownership of @date_time is taken. The data in @date_time is managed by the #GstMpegtsSection
*
* Returns: (transfer full): the #GstMpegtsSection
*/
GstMpegtsSection *
gst_mpegts_section_from_tdt (GstDateTime * date_time)
{
    GstMpegtsSection *section;

    g_return_val_if_fail (date_time != NULL, NULL);

    section = _gst_mpegts_section_init (0x14, GST_MTS_TABLE_ID_TIME_DATE, GST_MPEGTS_SECTION_TDT);

    section->short_section = TRUE;
    section->subtable_extension = 0;
    section->cached_parsed = (gpointer) date_time;
    section->packetizer = _packetize_tdt;
    section->destroy_parsed = (GDestroyNotify) gst_date_time_unref;

    return section;
}