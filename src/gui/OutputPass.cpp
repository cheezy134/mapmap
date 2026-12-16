/*
 * OutputPass.cpp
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

#include "OutputPass.h"

#include <QDebug>
#include <QOpenGLFramebufferObject>
#include <QOpenGLFunctions>
#include <QOpenGLShaderProgram>
#include <QGenericMatrix>
#include <QVector2D>
#include <algorithm>
#include <cmath>

namespace mmp {

namespace {

/// First version of desktop OpenGL whose framebuffers take images of floats.
const int FLOAT_FRAMEBUFFER_MAJOR_VERSION = 3;

/// The smallest gamma the shader divides by.
const double MIN_GAMMA = 0.01;

/// Bits of a channel of a window that does not say.
const int DEFAULT_CHANNEL_BITS = 8;

/// Corners of the window, in clip coordinates, as a strip of two triangles.
const GLfloat CORNERS[] = { -1, -1,   1, -1,   -1, 1,   1, 1 };
const int CORNER_COUNT = 4;
const int CORNER_COMPONENTS = 2;

const char* const VERTEX_SHADER =
  "#version 120\n"
  "attribute vec2 corner;\n"
  "varying vec2 position;\n"
  "void main() {\n"
  "  position = corner * 0.5 + 0.5;\n"
  "  gl_Position = vec4(corner, 0.0, 1.0);\n"
  "}\n";

// The keystone first finds the point of the image drawn at each pixel of the window, through the
// perspective of OutputKeystone::windowToImage(), black outside the image; while the keystone is
// being set, a thin outline shows the edges of the image and a ring the corner chosen. The picture
// adjustments then act on the colours as the window shows them, in the order of
// PictureAdjustment. The dithering then adds to each pixel a noise of a triangular distribution,
// from one step of the window below to one step above, the same at every image: it turns the
// bands of a gradient into a grain too fine to see, without moving. Edge blending and
// calibration will come before it.
const char* const FRAGMENT_SHADER =
  "#version 120\n"
  "uniform sampler2D image;\n"
  "uniform float steps;\n"
  "uniform float brightness;\n"
  "uniform float contrast;\n"
  "uniform float saturation;\n"
  "uniform vec3 gains;\n"
  "uniform float inverseGamma;\n"
  "uniform bool keystone;\n"
  "uniform mat3 windowToImage;\n"
  "uniform bool guides;\n"
  "uniform vec2 markedCorner;\n"
  "varying vec2 position;\n"
  "const vec3 LUMA = vec3(0.2126, 0.7152, 0.0722);\n"
  "float noise(vec2 pixel) {\n"
  "  return fract(sin(dot(pixel, vec2(12.9898, 78.233))) * 43758.5453);\n"
  "}\n"
  "const vec3 OUTLINE = vec3(0.0, 1.0, 0.4);\n"
  "const vec3 MARK = vec3(1.0, 0.85, 0.0);\n"
  "const float OUTLINE_PIXELS = 2.0;\n"
  "const float MARK_RADIUS = 18.0;\n"
  "const float MARK_WIDTH = 3.0;\n"
  "void main() {\n"
  "  vec2 at = position;\n"
  "  bool inside = true;\n"
  "  float edgePixels = 1e6;\n"
  "  if (keystone) {\n"
  "    vec3 h = windowToImage * vec3(position.x, 1.0 - position.y, 1.0);\n"
  "    vec2 s = h.xy / h.z;\n"
  "    inside = h.z > 0.0 && all(greaterThanEqual(s, vec2(0.0))) && all(lessThanEqual(s, vec2(1.0)));\n"
  "    vec2 toEdge = min(s, 1.0 - s) / max(fwidth(s), vec2(1e-6));\n"
  "    edgePixels = min(toEdge.x, toEdge.y);\n"
  "    at = vec2(s.x, 1.0 - s.y);\n"
  "  }\n"
  "  if (guides) {\n"
  "    float ring = abs(distance(gl_FragCoord.xy, markedCorner) - MARK_RADIUS);\n"
  "    if (ring < MARK_WIDTH) { gl_FragColor = vec4(MARK, 1.0); return; }\n"
  "    if (inside && edgePixels < OUTLINE_PIXELS) { gl_FragColor = vec4(OUTLINE, 1.0); return; }\n"
  "  }\n"
  "  if (!inside) { gl_FragColor = vec4(0.0, 0.0, 0.0, 1.0); return; }\n"
  "  vec3 color = texture2D(image, at).rgb;\n"
  "  color = (color - 0.5) * contrast + 0.5 + brightness;\n"
  "  color = mix(vec3(dot(color, LUMA)), color, saturation);\n"
  "  color = clamp(color * gains, 0.0, 1.0);\n"
  "  color = pow(color, vec3(inverseGamma));\n"
  "  float dither = noise(gl_FragCoord.xy) + noise(gl_FragCoord.xy + vec2(0.5, 0.25)) - 1.0;\n"
  "  gl_FragColor = vec4(clamp(color + dither / steps, 0.0, 1.0), 1.0);\n"
  "}\n";

/// Returns the matrix of @a transform for a shader, which multiplies a column (x, y, 1).
QMatrix3x3 matrixOf(const QTransform& transform)
{
  const float values[] = {
    float(transform.m11()), float(transform.m21()), float(transform.m31()),
    float(transform.m12()), float(transform.m22()), float(transform.m32()),
    float(transform.m13()), float(transform.m23()), float(transform.m33()),
  };
  return QMatrix3x3(values);
}

/// Returns the format of the images, of half floats if @a floats, with @a samples per pixel.
QOpenGLFramebufferObjectFormat imageFormat(bool floats, int samples, bool depthAndStencil)
{
  QOpenGLFramebufferObjectFormat format;
  format.setSamples(samples);
  // Otherwise the default of Qt: 8 bits per channel.
  if (floats)
    format.setInternalTextureFormat(GL_RGBA16F);
  format.setAttachment(depthAndStencil ? QOpenGLFramebufferObject::CombinedDepthStencil
                                       : QOpenGLFramebufferObject::NoAttachment);
  return format;
}

} // namespace

OutputPass::OutputPass() = default;

OutputPass::~OutputPass()
{
  // The images belong to the context, which may be gone: only what is not on the card is freed.
  if (QOpenGLContext::currentContext())
    release();
  else
  {
    (void) _multisampled.release();
    (void) _image.release();
    (void) _program.release();
  }
}

bool OutputPass::isSupported(QOpenGLContext* context)
{
  if (!context || context->isOpenGLES())
    return false;
  return context->format().majorVersion() >= FLOAT_FRAMEBUFFER_MAJOR_VERSION
      || context->hasExtension(QByteArrayLiteral("GL_ARB_texture_float"));
}

float OutputPass::channelSteps(int bits)
{
  if (bits <= 0)
    bits = DEFAULT_CHANNEL_BITS;
  return float(std::ldexp(1.0, bits) - 1.0);
}

bool OutputPass::begin(const QSize& pixels, int samples)
{
  if (_failed || pixels.isEmpty())
    return false;
  QOpenGLContext* context = QOpenGLContext::currentContext();
  if (!context)
    return false;
  const bool floats = _highPrecision && isSupported(context);
  if (!_program && !_makeProgram())
  {
    _failed = true;
    return false;
  }

  if (!_image || _image->size() != pixels || _samples != samples || _floats != floats)
  {
    _multisampled.reset();
    _image.reset();
    _samples = samples;
    _floats = floats;
    if (samples > 0)
      _multisampled = std::make_unique<QOpenGLFramebufferObject>(pixels, imageFormat(floats, samples, true));
    // Drawn into straight, without samples: needs what QPainter needs.
    _image = std::make_unique<QOpenGLFramebufferObject>(pixels, imageFormat(floats, 0, samples == 0));
    if (!_image->isValid() || (_multisampled && !_multisampled->isValid()))
    {
      qWarning() << "The output is drawn straight into its window: this graphics card cannot draw into"
                 << (floats ? "images of floats." : "images.");
      _multisampled.reset();
      _image.reset();
      _failed = true;
      return false;
    }
  }

  QOpenGLFramebufferObject* drawn = _multisampled ? _multisampled.get() : _image.get();
  drawn->bind();
  context->functions()->glViewport(0, 0, pixels.width(), pixels.height());
  return true;
}

void OutputPass::end(GLuint target, int bitsPerChannel)
{
  if (!_image)
    return;
  QOpenGLContext* context = QOpenGLContext::currentContext();
  QOpenGLFunctions* gl = context->functions();
  const QSize pixels = _image->size();
  if (_multisampled)
  {
    const QRect rect(QPoint(), pixels);
    QOpenGLFramebufferObject::blitFramebuffer(_image.get(), rect, _multisampled.get(), rect);
  }

  gl->glBindFramebuffer(GL_FRAMEBUFFER, target);
  gl->glViewport(0, 0, pixels.width(), pixels.height());
  // What QPainter may have left on.
  gl->glDisable(GL_BLEND);
  gl->glDisable(GL_SCISSOR_TEST);
  gl->glDisable(GL_DEPTH_TEST);
  gl->glDisable(GL_STENCIL_TEST);
  gl->glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);

  gl->glActiveTexture(GL_TEXTURE0);
  gl->glBindTexture(GL_TEXTURE_2D, _image->texture());
  // Pixel for pixel as it is; smoothed between pixels when the keystone moves them.
  const bool keystone = !_keystone.isIdentity() && _keystone.isValid();
  const GLint filter = keystone ? GL_LINEAR : GL_NEAREST;
  gl->glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, filter);
  gl->glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, filter);

  _program->bind();
  _program->setUniformValue("image", 0);
  _program->setUniformValue("steps", channelSteps(bitsPerChannel));
  _program->setUniformValue("brightness", float(_picture.brightness));
  _program->setUniformValue("contrast", float(_picture.contrast));
  _program->setUniformValue("saturation", float(_picture.saturation));
  _program->setUniformValue("gains", _picture.channelGains());
  _program->setUniformValue("inverseGamma", float(1.0 / std::max(_picture.gamma, MIN_GAMMA)));
  _program->setUniformValue("keystone", keystone);
  _program->setUniformValue("windowToImage", matrixOf(_keystone.windowToImage()));
  _program->setUniformValue("guides", _guides);
  // The corner chosen, in pixels of the window from its bottom left, as gl_FragCoord.
  const QPointF marked = _keystone.corners[qBound(0, _markedCorner, int(OutputKeystone::CornerCount) - 1)];
  _program->setUniformValue("markedCorner", QVector2D(float(marked.x() * pixels.width()),
                                                      float((1.0 - marked.y()) * pixels.height())));
  const int corner = _program->attributeLocation("corner");
  // No buffer bound: the corners are read from memory.
  gl->glBindBuffer(GL_ARRAY_BUFFER, 0);
  _program->enableAttributeArray(corner);
  _program->setAttributeArray(corner, GL_FLOAT, CORNERS, CORNER_COMPONENTS);
  gl->glDrawArrays(GL_TRIANGLE_STRIP, 0, CORNER_COUNT);
  _program->disableAttributeArray(corner);
  _program->release();
  gl->glBindTexture(GL_TEXTURE_2D, 0);
}

void OutputPass::release()
{
  _multisampled.reset();
  _image.reset();
  _program.reset();
}

bool OutputPass::_makeProgram()
{
  auto program = std::make_unique<QOpenGLShaderProgram>();
  if (!program->addShaderFromSourceCode(QOpenGLShader::Vertex, VERTEX_SHADER)
      || !program->addShaderFromSourceCode(QOpenGLShader::Fragment, FRAGMENT_SHADER)
      || !program->link())
  {
    qWarning() << "The output is drawn straight into its window: its shader does not compile:"
               << program->log();
    return false;
  }
  _program = std::move(program);
  return true;
}

}
