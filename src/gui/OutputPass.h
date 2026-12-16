/*
 * OutputPass.h
 *
 * (c) 2026 MapMap contributors
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 */

#ifndef OUTPUTPASS_H_
#define OUTPUTPASS_H_

#include "OutputKeystone.h"
#include "PictureAdjustment.h"

#include <QOpenGLContext>
#include <QSize>
#include <memory>

class QOpenGLFramebufferObject;
class QOpenGLShaderProgram;

namespace mmp {

/**
 * The last step of the image of an output: the canvas is drawn into an image of half floats,
 * then copied to the window by a shader.
 *
 * Layers blended over each other, opacities and fades keep their precision until that copy,
 * which adds a slight dithering of one step of the window, so that a gradient shows no bands on
 * a projector. The shader is the place of what acts on the whole output, pixel by pixel:
 * picture adjustments, edge blending, colour calibration.
 *
 * The image is of half floats when highPrecision is set and the graphics card can draw into
 * them (see isSupported()); otherwise of 8 bits per channel, which still applies the picture
 * adjustments.
 */
class OutputPass
{
public:
  OutputPass();
  ~OutputPass();

  OutputPass(const OutputPass&) = delete;
  OutputPass& operator=(const OutputPass&) = delete;

  /// Returns true if @a context can draw into images of half floats.
  static bool isSupported(QOpenGLContext* context);

  /// Draws into an image of half floats where the card can, or of 8 bits per channel. On by default.
  void setHighPrecision(bool highPrecision) { _highPrecision = highPrecision; }

  /// Returns true if the last image was drawn into half floats.
  bool drewInHighPrecision() const { return _image && _floats; }

  /// Sets the picture adjustments applied to the whole image as it is copied to the window.
  void setPictureAdjustment(const PictureAdjustment& adjustment) { _picture = adjustment; }

  /// Returns the picture adjustments applied to the whole image.
  const PictureAdjustment& pictureAdjustment() const { return _picture; }

  /// Sets where the corners of the image go in the window (see OutputKeystone).
  void setKeystone(const OutputKeystone& keystone) { _keystone = keystone; }

  /**
   * Shows, or hides, the guides of the keystone: an outline around the image and a ring around
   * the corner @a markedCorner (an OutputKeystone::Corner), drawn over the image.
   */
  void setKeystoneGuides(bool shown, int markedCorner) { _guides = shown; _markedCorner = markedCorner; }

  /**
   * Binds the image to draw the canvas into, of @a pixels, with @a samples per pixel to smooth
   * the edges, or none with 0, and sets the viewport over it. Returns false if it cannot be
   * made: the canvas is then drawn straight into the window, and every later call returns false.
   * The context of the window must be current.
   */
  bool begin(const QSize& pixels, int samples);

  /**
   * Copies the image drawn since begin() into the framebuffer @a target, of the window, which has
   * @a bitsPerChannel bits for each of red, green and blue.
   */
  void end(GLuint target, int bitsPerChannel);

  /// Frees the images and the shader. The context they were made in must be current.
  void release();

  /// Returns the steps of a colour channel of @a bits bits: 255 for 8 bits, 1023 for 10.
  static float channelSteps(int bits);

private:
  bool _makeProgram();

  /// The image the canvas is drawn into, with samples per pixel, when they smooth the edges.
  std::unique_ptr<QOpenGLFramebufferObject> _multisampled;
  /// The image the window is drawn from, one sample per pixel.
  std::unique_ptr<QOpenGLFramebufferObject> _image;
  std::unique_ptr<QOpenGLShaderProgram> _program;
  /// True once an image or the shader could not be made.
  bool _failed = false;
  /// Samples per pixel of _multisampled.
  int _samples = 0;
  /// True if the images are wanted in half floats (see setHighPrecision()).
  bool _highPrecision = true;
  /// True if the images are of half floats.
  bool _floats = false;
  PictureAdjustment _picture;
  OutputKeystone _keystone;
  /// True while the guides of the keystone are shown (see setKeystoneGuides()).
  bool _guides = false;
  /// The corner ringed by the guides.
  int _markedCorner = OutputKeystone::TopLeft;
};

}

#endif /* OUTPUTPASS_H_ */
