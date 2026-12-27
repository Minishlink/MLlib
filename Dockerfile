FROM devkitpro/devkitppc:20190212

# "make install" copies the library there, as any user
RUN mkdir -p /opt/devkitpro/MLlib && chmod 777 /opt/devkitpro/MLlib

WORKDIR /mllib
