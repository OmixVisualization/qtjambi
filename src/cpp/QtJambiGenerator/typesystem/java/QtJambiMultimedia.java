/****************************************************************************
**
** Copyright (C) 2009-2026 Dr. Peter Droste, Omix Visualization GmbH & Co. KG. All rights reserved.
**
** This file is part of Qt Jambi.
**
** $BEGIN_LICENSE$
**
** GNU Lesser General Public License Usage
** This file may be used under the terms of the GNU Lesser
** General Public License version 2.1 as published by the Free Software
** Foundation and appearing in the file LICENSE.LGPL included in the
** packaging of this file.  Please review the following information to
** ensure the GNU Lesser General Public License version 2.1 requirements
** will be met: http://www.gnu.org/licenses/old-licenses/lgpl-2.1.html.
**
** GNU General Public License Usage
** Alternatively, this file may be used under the terms of the GNU
** General Public License version 3.0 as published by the Free Software
** Foundation and appearing in the file LICENSE.GPL included in the
** packaging of this file.  Please review the following information to
** ensure the GNU General Public License version 3.0 requirements will be
** met: http://www.gnu.org/copyleft/gpl.html.
**
** $END_LICENSE$
**
** This file is provided AS IS with NO WARRANTY OF ANY KIND, INCLUDING THE
** WARRANTY OF DESIGN, MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE.
**
****************************************************************************/

class QAudioFormat__{
    public static @NonNull ChannelConfig channelConfig(@NonNull AudioChannelPosition @NonNull... channels) {
        int value = 0;
        for (AudioChannelPosition channel : channels) {
            value |= (0x01 << channel.value());
        }
        return ChannelConfig.resolve(value);
    }
}// class

class QAudioBuffer__{

    public final @NonNull QAudioFrame.AsByte dataAsU8M(){
        return QAudioFrame.dataAsAudioFrame(dataAsBuffer(), QAudioFormat.ChannelConfig.ChannelConfigMono);
    }

    public final @NonNull QAudioFrame.AsShort dataAsS16M(){
        return QAudioFrame.dataAsAudioFrame(dataAsBuffer().asShortBuffer(), QAudioFormat.ChannelConfig.ChannelConfigMono);
    }

    public final @NonNull QAudioFrame.AsInt dataAsS32M(){
        return QAudioFrame.dataAsAudioFrame(dataAsBuffer().asIntBuffer(), QAudioFormat.ChannelConfig.ChannelConfigMono);
    }

    public final @NonNull QAudioFrame.AsFloat dataAsF32M(){
        return QAudioFrame.dataAsAudioFrame(dataAsBuffer().asFloatBuffer(), QAudioFormat.ChannelConfig.ChannelConfigMono);
    }

    public final @NonNull QAudioFrame.AsByte dataAsU8S(){
        return QAudioFrame.dataAsAudioFrame(dataAsBuffer(), QAudioFormat.ChannelConfig.ChannelConfigStereo);
    }

    public final @NonNull QAudioFrame.AsShort dataAsS16S(){
        return QAudioFrame.dataAsAudioFrame(dataAsBuffer().asShortBuffer(), QAudioFormat.ChannelConfig.ChannelConfigStereo);
    }

    public final @NonNull QAudioFrame.AsInt dataAsS32S(){
        return QAudioFrame.dataAsAudioFrame(dataAsBuffer().asIntBuffer(), QAudioFormat.ChannelConfig.ChannelConfigStereo);
    }

    public final @NonNull QAudioFrame.AsFloat dataAsF32S(){
        return QAudioFrame.dataAsAudioFrame(dataAsBuffer().asFloatBuffer(), QAudioFormat.ChannelConfig.ChannelConfigStereo);
    }
}// class

class QAudioSink__{
    /**
     * 32 bit floating point data processor for this source.
     * @see QAudioSink#start(FloatConsumer)
     */
    public interface FloatConsumer extends java.util.function.Consumer<io.qt.core.@NonNull QSpan<Float>>{}
    /**
     * 32 bit integer data processor for this source.
     * @see QAudioSink#start(IntConsumer)
     */
    public interface IntConsumer extends java.util.function.Consumer<io.qt.core.@NonNull QSpan<Integer>>{}
    /**
     * 16 bit integer data processor for this source.
     * @see QAudioSink#start(ShortConsumer)
     */
    public interface ShortConsumer extends java.util.function.Consumer<io.qt.core.@NonNull QSpan<Short>>{}
    /**
     * 8 bit integer data processor for this source.
     * @see QAudioSink#start(ByteConsumer)
     */
    public interface ByteConsumer extends java.util.function.Consumer<io.qt.core.@NonNull QSpan<Byte>>{}
}// class

class QAudioSource__{
    /**
     * 32 bit floating point data processor for this source.
     * @see QAudioSource#start(FloatConsumer)
     */
    public interface FloatConsumer extends java.util.function.Consumer<io.qt.core.@NonNull QConstSpan<Float>>{}
    /**
     * 32 bit integer data processor for this source.
     * @see QAudioSource#start(IntConsumer)
     */
    public interface IntConsumer extends java.util.function.Consumer<io.qt.core.@NonNull QConstSpan<Integer>>{}
    /**
     * 16 bit integer data processor for this source.
     * @see QAudioSource#start(ShortConsumer)
     */
    public interface ShortConsumer extends java.util.function.Consumer<io.qt.core.@NonNull QConstSpan<Short>>{}
    /**
     * 8 bit integer data processor for this source.
     * @see QAudioSource#start(ByteConsumer)
     */
    public interface ByteConsumer extends java.util.function.Consumer<io.qt.core.@NonNull QConstSpan<Byte>>{}
}// class

